#include "platform/SecureConnection.h"

#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/pkcs5.h>
#include <mbedtls/platform_util.h>
#include <mbedtls/sha256.h>
#include <mbedtls/ssl.h>
#include <mbedtls/ssl_ciphersuites.h>
#include <psa/crypto.h>

#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstring>

namespace platform {

namespace {

using namespace std::chrono_literals;

constexpr char MAGIC[] = {'M', 'C', 'P', 'L', 'U', 'S'};
constexpr size_t SALT_SIZE = 16, GREETING_SIZE = sizeof MAGIC + 2 + SALT_SIZE;
constexpr char ALPHABET[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // Without the ones that look alike
constexpr size_t CODE_LENGTH = 8, KEY_SIZE = 32;
constexpr unsigned KEY_ROUNDS = 200000; // Makes it slow to try all codes with a recorded connection
constexpr char IDENTITY[] = "minicraft-plus";

constexpr auto HANDSHAKE_TIME = 10s, SILENCE_TIME = 10s;
constexpr auto PAUSE_AFTER_FAILURE = 500ms;
constexpr size_t MAX_WAITING = 4;            // Connections in the handshake
constexpr size_t MAX_UNSENT = 4 << 20;       // Bytes
constexpr size_t MAX_UNREAD_MESSAGES = 256;  // The rest stays in the network.
constexpr size_t MAX_READ = 1 << 20;         // Bytes for each update

const int CIPHERS[] = {MBEDTLS_TLS1_3_AES_128_GCM_SHA256, MBEDTLS_TLS1_3_CHACHA20_POLY1305_SHA256, 0};

bool isLocal(uint32_t ip) {
	auto in = [ip](uint32_t network, int bits) { return ip >> (32 - bits) == network >> (32 - bits); };
	return in(0x0A000000, 8) || in(0xAC100000, 12) || in(0xC0A80000, 16) || in(0x7F000000, 8) || in(0xA9FE0000, 16) || in(0x64400000, 10);
}

bool prepareSocket(int socket) {
	const int yes = 1;
	setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
	fcntl(socket, F_SETFD, FD_CLOEXEC);
	return fcntl(socket, F_SETFL, fcntl(socket, F_GETFL) | O_NONBLOCK) == 0;
}

bool wouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }

int sendBytes(void* context, const unsigned char* bytes, size_t length) {
	const ssize_t result = ::send(*static_cast<int*>(context), bytes, length, MSG_NOSIGNAL);
	if (result >= 0) return static_cast<int>(result);
	return wouldBlock() ? MBEDTLS_ERR_SSL_WANT_WRITE : MBEDTLS_ERR_NET_SEND_FAILED;
}

int receiveBytes(void* context, unsigned char* bytes, size_t length) {
	const ssize_t result = ::recv(*static_cast<int*>(context), bytes, length, 0);
	if (result >= 0) return static_cast<int>(result);
	return wouldBlock() ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_NET_RECV_FAILED;
}

/** Whether the function of Mbed TLS only has to be called again. */
bool isWaiting(int result) {
	return result == MBEDTLS_ERR_SSL_WANT_READ || result == MBEDTLS_ERR_SSL_WANT_WRITE || result == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET;
}

} // namespace

/** The settings and the key of the encryption, which the connections of a listener share. */
struct SecureConnection::Tls {
	mbedtls_ssl_config config;
	bool ready = false;

	Tls(bool isHost, const std::string& code, const uint8_t* salt) {
		mbedtls_ssl_config_init(&config);
		uint8_t key[KEY_SIZE];
		ready = psa_crypto_init() == PSA_SUCCESS
				&& mbedtls_ssl_config_defaults(&config, isHost ? MBEDTLS_SSL_IS_SERVER : MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM,
					   MBEDTLS_SSL_PRESET_DEFAULT) == 0
				&& mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256, reinterpret_cast<const uint8_t*>(code.data()), code.size(), salt, SALT_SIZE,
					   KEY_ROUNDS, sizeof key, key) == 0
				&& mbedtls_ssl_conf_psk(&config, key, sizeof key, reinterpret_cast<const uint8_t*>(IDENTITY), sizeof IDENTITY - 1) == 0;
		mbedtls_platform_zeroize(key, sizeof key);
		mbedtls_ssl_conf_rng(&config, random, nullptr);
		mbedtls_ssl_conf_min_tls_version(&config, MBEDTLS_SSL_VERSION_TLS1_3);
		mbedtls_ssl_conf_max_tls_version(&config, MBEDTLS_SSL_VERSION_TLS1_3);
		// Without the ephemeral exchange, who learns the code later could read everything.
		mbedtls_ssl_conf_tls13_key_exchange_modes(&config, MBEDTLS_SSL_TLS1_3_KEY_EXCHANGE_MODE_PSK_EPHEMERAL);
		mbedtls_ssl_conf_ciphersuites(&config, CIPHERS);
	}
	~Tls() { mbedtls_ssl_config_free(&config); }

	static int random(void*, unsigned char* bytes, size_t count) { return psa_generate_random(bytes, count) == PSA_SUCCESS ? 0 : -1; }
};

struct SecureConnection::Session {
	mbedtls_ssl_context ssl;
	Session() { mbedtls_ssl_init(&ssl); }
	~Session() { mbedtls_ssl_free(&ssl); }
};

SecureConnection::SecureConnection(bool isHost, int version, size_t maxMessage) : isHost(isHost), version(version), maxMessage(maxMessage) {}

SecureConnection::~SecureConnection() { fail(Error::None); }

bool SecureConnection::isLocalAddress(const std::string& address) {
	in_addr parsed {};
	return inet_pton(AF_INET, address.c_str(), &parsed) == 1 && isLocal(ntohl(parsed.s_addr));
}

std::vector<std::string> SecureConnection::getOwnAddresses() {
	std::vector<std::string> addresses;
	ifaddrs* list = nullptr;
	if (getifaddrs(&list) != 0) return addresses;
	for (ifaddrs* entry = list; entry != nullptr; entry = entry->ifa_next) {
		if (entry->ifa_addr == nullptr || entry->ifa_addr->sa_family != AF_INET || !(entry->ifa_flags & IFF_UP) || entry->ifa_flags & IFF_LOOPBACK) continue;
		const in_addr ip = reinterpret_cast<sockaddr_in*>(entry->ifa_addr)->sin_addr;
		char text[INET_ADDRSTRLEN];
		if (isLocal(ntohl(ip.s_addr)) && inet_ntop(AF_INET, &ip, text, sizeof text)) addresses.emplace_back(text);
	}
	freeifaddrs(list);
	// The ones of routers at home first. The others are often of virtual networks.
	std::stable_partition(addresses.begin(), addresses.end(), [](const std::string& address) { return address.rfind("192.168.", 0) == 0; });
	return addresses;
}

std::vector<uint8_t> SecureConnection::randomBytes(size_t count) {
	std::vector<uint8_t> bytes(count);
	if (psa_crypto_init() != PSA_SUCCESS || psa_generate_random(bytes.data(), count) != PSA_SUCCESS) bytes.clear();
	return bytes;
}

std::string SecureConnection::fingerprint(const std::vector<uint8_t>& bytes) {
	uint8_t hash[32];
	if (mbedtls_sha256(bytes.data(), bytes.size(), hash, 0) != 0) return "";
	std::string text;
	for (int i = 0; i < 16; i++) {
		text += "0123456789abcdef"[hash[i] >> 4];
		text += "0123456789abcdef"[hash[i] & 15];
	}
	return text;
}

std::unique_ptr<SecureConnection> SecureConnection::connect(const std::string& address, int port, const std::string& code, int version, size_t maxMessage) {
	std::unique_ptr<SecureConnection> connection(new SecureConnection(false, version, maxMessage));
	if (!isLocalAddress(address) || port <= 0 || port > 65535) {
		connection->fail(Error::Address);
		return connection;
	}
	connection->code = code;
	sockaddr_in target {};
	target.sin_family = AF_INET;
	target.sin_port = htons(static_cast<uint16_t>(port));
	inet_pton(AF_INET, address.c_str(), &target.sin_addr);
	connection->socket = ::socket(AF_INET, SOCK_STREAM, 0);
	if (connection->socket < 0 || !prepareSocket(connection->socket)
		|| (::connect(connection->socket, reinterpret_cast<sockaddr*>(&target), sizeof target) != 0 && errno != EINPROGRESS)) {
		connection->fail(Error::Unreachable);
	}
	return connection;
}

void SecureConnection::fail(Error newError) {
	if (stage != Stage::Closed) error = newError;
	stage = Stage::Closed;
	session.reset();
	if (socket >= 0) ::close(socket);
	socket = -1;
}

void SecureConnection::close() {
	if (stage == Stage::Open) {
		write();
		if (stage == Stage::Open) mbedtls_ssl_close_notify(&session->ssl);
	}
	fail(Error::None);
}

void SecureConnection::update() {
	if (stage != Stage::Closed && stage != Stage::Open && Clock::now() - started > HANDSHAKE_TIME) {
		fail(stage == Stage::Connecting ? Error::Unreachable : Error::Lost);
	}
	if (stage == Stage::Connecting) {
		pollfd state {socket, POLLOUT, 0};
		if (poll(&state, 1, 0) <= 0) return;
		int problem = 0;
		socklen_t size = sizeof problem;
		if (getsockopt(socket, SOL_SOCKET, SO_ERROR, &problem, &size) != 0 || problem != 0) return fail(Error::Unreachable);
		stage = Stage::Greeting;
	}
	if (stage == Stage::Greeting) greet();
	if (stage == Stage::Handshake) handshake();
	if (stage == Stage::Open) read();
	if (stage == Stage::Open) write();
	if (stage == Stage::Open && Clock::now() - lastReceived > SILENCE_TIME) fail(Error::Lost);
}

void SecureConnection::greet() {
	if (!isHost) greeting.resize(GREETING_SIZE);
	while (greeted < GREETING_SIZE) {
		const ssize_t count = isHost ? ::send(socket, greeting.data() + greeted, GREETING_SIZE - greeted, MSG_NOSIGNAL)
									 : ::recv(socket, greeting.data() + greeted, GREETING_SIZE - greeted, 0);
		if (count <= 0) {
			if (count < 0 && wouldBlock()) return;
			return fail(Error::Lost);
		}
		greeted += static_cast<size_t>(count);
	}
	if (!isHost) {
		if (std::memcmp(greeting.data(), MAGIC, sizeof MAGIC) != 0) return fail(Error::Unreachable);
		if ((greeting[sizeof MAGIC] << 8 | greeting[sizeof MAGIC + 1]) != version) return fail(Error::Version);
		tls = std::make_shared<Tls>(false, code, greeting.data() + sizeof MAGIC + 2);
		mbedtls_platform_zeroize(code.data(), code.size());
	}
	startHandshake();
}

void SecureConnection::startHandshake() {
	session = std::make_unique<Session>();
	if (!tls->ready || mbedtls_ssl_setup(&session->ssl, &tls->config) != 0) return fail(Error::Lost);
	mbedtls_ssl_set_hostname(&session->ssl, nullptr); // There are no certificates. The code proves who the host is.
	mbedtls_ssl_set_bio(&session->ssl, &socket, sendBytes, receiveBytes, nullptr);
	stage = Stage::Handshake;
}

void SecureConnection::handshake() {
	const int result = mbedtls_ssl_handshake(&session->ssl);
	if (isWaiting(result)) return;
	if (result != 0) return fail(Error::Code);
	lastReceived = Clock::now();
	stage = Stage::Open;
}

bool SecureConnection::send(const std::vector<uint8_t>& message) {
	if (stage != Stage::Open || getUnsentBytes() + message.size() > MAX_UNSENT) return false;
	const auto size = static_cast<uint32_t>(message.size());
	for (int shift = 24; shift >= 0; shift -= 8) outgoing.push_back(static_cast<uint8_t>(size >> shift));
	outgoing.insert(outgoing.end(), message.begin(), message.end());
	return true;
}

void SecureConnection::write() {
	while (sent < outgoing.size()) {
		// Mbed TLS wants the same length again when the network was not ready.
		if (writing == 0) writing = std::min<size_t>(outgoing.size() - sent, MBEDTLS_SSL_OUT_CONTENT_LEN);
		const int result = mbedtls_ssl_write(&session->ssl, outgoing.data() + sent, writing);
		if (isWaiting(result)) break;
		if (result <= 0) return fail(Error::Lost);
		sent += static_cast<size_t>(result);
		writing = 0;
	}
	if (sent == outgoing.size()) {
		outgoing.clear();
		sent = 0;
	} else if (sent > MAX_UNSENT) {
		outgoing.erase(outgoing.begin(), outgoing.begin() + static_cast<std::ptrdiff_t>(sent));
		sent = 0;
	}
}

void SecureConnection::read() {
	uint8_t bytes[16384];
	for (size_t total = 0; total < MAX_READ && messages.size() < MAX_UNREAD_MESSAGES;) {
		const int result = mbedtls_ssl_read(&session->ssl, bytes, sizeof bytes);
		if (isWaiting(result)) break;
		if (result <= 0) return fail(Error::Lost); // Also the regular end
		total += static_cast<size_t>(result);
		lastReceived = Clock::now();
		incoming.insert(incoming.end(), bytes, bytes + result);
		splitMessages();
		if (stage != Stage::Open) return;
	}
}

void SecureConnection::splitMessages() {
	size_t start = 0;
	while (incoming.size() - start >= 4) {
		const uint8_t* head = incoming.data() + start;
		const size_t size = static_cast<size_t>(head[0]) << 24 | head[1] << 16 | head[2] << 8 | head[3];
		if (size > maxMessage) return fail(Error::Lost);
		if (incoming.size() - start - 4 < size) break;
		messages.emplace_back(head + 4, head + 4 + size);
		start += 4 + size;
	}
	incoming.erase(incoming.begin(), incoming.begin() + static_cast<std::ptrdiff_t>(start));
}

bool SecureConnection::receive(std::vector<uint8_t>& message) {
	if (messages.empty()) return false;
	message = std::move(messages.front());
	messages.pop_front();
	return true;
}

SecureListener::SecureListener(int wantedPort, int version, size_t maxMessage) : version(version), maxMessage(maxMessage) {
	const std::vector<uint8_t> random = SecureConnection::randomBytes(CODE_LENGTH + SALT_SIZE);
	if (random.empty()) return;
	static_assert(sizeof ALPHABET - 1 == 32); // So all characters are equally likely.
	for (size_t i = 0; i < CODE_LENGTH; i++) code += ALPHABET[random[i] % 32];
	greeting.assign(MAGIC, MAGIC + sizeof MAGIC);
	greeting.push_back(static_cast<uint8_t>(version >> 8));
	greeting.push_back(static_cast<uint8_t>(version));
	greeting.insert(greeting.end(), random.begin() + CODE_LENGTH, random.end());
	tls = std::make_shared<SecureConnection::Tls>(true, code, random.data() + CODE_LENGTH);
	if (!tls->ready) return;

	const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) return;
	const int yes = 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
	sockaddr_in address {};
	address.sin_family = AF_INET;
	address.sin_port = htons(static_cast<uint16_t>(wantedPort));
	address.sin_addr.s_addr = htonl(INADDR_ANY);
	socklen_t size = sizeof address;
	if (!prepareSocket(fd) || bind(fd, reinterpret_cast<sockaddr*>(&address), size) != 0 || listen(fd, 32) != 0
		|| getsockname(fd, reinterpret_cast<sockaddr*>(&address), &size) != 0) {
		::close(fd);
		return;
	}
	socket = fd;
	port = ntohs(address.sin_port);
}

SecureListener::~SecureListener() {
	if (socket >= 0) ::close(socket);
}

void SecureListener::update() {
	const auto now = SecureConnection::Clock::now();
	while (socket >= 0 && waiting.size() < MAX_WAITING && now >= pausedUntil) {
		sockaddr_in address {};
		socklen_t size = sizeof address;
		const int fd = ::accept(socket, reinterpret_cast<sockaddr*>(&address), &size);
		if (fd < 0) break;
		if (!isLocal(ntohl(address.sin_addr.s_addr)) || !prepareSocket(fd)) {
			::close(fd);
			continue;
		}
		std::unique_ptr<SecureConnection> connection(new SecureConnection(true, version, maxMessage));
		connection->socket = fd;
		connection->stage = SecureConnection::Stage::Greeting;
		connection->greeting = greeting;
		connection->tls = tls;
		waiting.push_back(std::move(connection));
	}
	for (auto& connection : waiting) {
		if (!connection->isOpen()) connection->update();
		if (connection->isClosed()) pausedUntil = now + PAUSE_AFTER_FAILURE; // Nobody can try many codes.
	}
	std::erase_if(waiting, [](const auto& connection) { return connection->isClosed(); });
}

std::unique_ptr<SecureConnection> SecureListener::accept() {
	for (auto entry = waiting.begin(); entry != waiting.end(); ++entry) {
		if (!(*entry)->isOpen()) continue;
		auto connection = std::move(*entry);
		waiting.erase(entry);
		return connection;
	}
	return nullptr;
}

} // namespace platform

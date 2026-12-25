#include "TestFramework.h"

#include "platform/SecureConnection.h"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <functional>
#include <thread>

/** The encrypted connection of the multiplayer. */

using platform::SecureConnection;
using platform::SecureListener;
using Bytes = std::vector<uint8_t>;

namespace {

constexpr int VERSION = 7;
constexpr size_t HOST_LIMIT = 100, GUEST_LIMIT = 300000;

struct Pair {
	SecureListener listener;
	std::unique_ptr<SecureConnection> guest, host;

	explicit Pair(std::string code = "", int version = VERSION) : listener(0, VERSION, HOST_LIMIT) {
		CHECK(listener.isOpen());
		guest = SecureConnection::connect("127.0.0.1", listener.getPort(), code.empty() ? listener.getCode() : code, version, GUEST_LIMIT);
	}
	void update() {
		listener.update();
		if (auto accepted = listener.accept()) host = std::move(accepted);
		if (host) host->update();
		guest->update();
	}
	bool updateUntil(const std::function<bool()>& condition, int seconds = 5) {
		const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
		while (!condition()) {
			if (std::chrono::steady_clock::now() > end) return false;
			update();
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		return true;
	}
	bool open() {
		return updateUntil([&] { return host && guest->isOpen(); });
	}
};

/** A client that is not the game. */
int rawSocket(int port) {
	const int fd = socket(AF_INET, SOCK_STREAM, 0);
	sockaddr_in address {};
	address.sin_family = AF_INET;
	address.sin_port = htons(static_cast<uint16_t>(port));
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	CHECK(connect(fd, reinterpret_cast<sockaddr*>(&address), sizeof address) == 0);
	return fd;
}

} // namespace

TEST(messages_arrive_in_both_directions) {
	Pair pair;
	CHECK(pair.open());
	Bytes large(250000);
	for (size_t i = 0; i < large.size(); i++) large[i] = static_cast<uint8_t>(i * 31 >> 3);
	CHECK(pair.host->send({1, 2, 3}));
	CHECK(pair.host->send(large));
	CHECK(pair.guest->send({9}));
	Bytes first, second, answer;
	CHECK(pair.updateUntil([&] {
		if (first.empty()) pair.guest->receive(first);
		else if (second.empty()) pair.guest->receive(second);
		if (answer.empty()) pair.host->receive(answer);
		return !second.empty() && !answer.empty();
	}));
	CHECK(first == Bytes({1, 2, 3}));
	CHECK(second == large);
	CHECK(answer == Bytes({9}));
}

TEST(wrong_code_is_refused) {
	Pair pair("AAAAAAAA");
	CHECK(pair.updateUntil([&] { return pair.guest->isClosed(); }));
	CHECK(pair.guest->getError() == SecureConnection::Error::Code);
	CHECK(!pair.host);
}

TEST(other_protocol_version_is_named) {
	Pair pair("", VERSION + 1);
	CHECK(pair.updateUntil([&] { return pair.guest->isClosed(); }));
	CHECK(pair.guest->getError() == SecureConnection::Error::Version);
}

TEST(too_long_message_closes_the_connection) {
	Pair pair;
	CHECK(pair.open());
	pair.guest->send(Bytes(HOST_LIMIT + 1));
	CHECK(pair.updateUntil([&] { return pair.host->isClosed(); }));
	CHECK(pair.updateUntil([&] { return pair.guest->isClosed(); }));
	CHECK(pair.guest->getError() == SecureConnection::Error::Lost);
}

TEST(last_message_arrives_before_the_end) {
	Pair pair;
	CHECK(pair.open());
	pair.host->send({5});
	pair.host->close();
	Bytes message;
	CHECK(pair.updateUntil([&] { return pair.guest->receive(message); }));
	CHECK(message == Bytes({5}));
	CHECK(pair.updateUntil([&] { return pair.guest->isClosed(); }));
}

TEST(garbage_does_not_stop_the_listener) {
	Pair pair;
	std::vector<int> sockets;
	for (int i = 0; i < 12; i++) { // More than may wait at once
		sockets.push_back(rawSocket(pair.listener.getPort()));
		const Bytes garbage(500, static_cast<uint8_t>(i * 37));
		CHECK(send(sockets.back(), garbage.data(), garbage.size(), MSG_NOSIGNAL) > 0);
	}
	CHECK(pair.updateUntil([&] { return pair.guest->isOpen() || pair.guest->isClosed(); }, 9));
	for (int fd : sockets) close(fd);
}

TEST(only_addresses_of_the_local_network) {
	for (const char* address : {"192.168.0.10", "10.1.2.3", "172.16.0.1", "172.31.255.255", "127.0.0.1", "169.254.3.4", "100.64.0.1"})
		CHECK(SecureConnection::isLocalAddress(address));
	for (const char* address : {"8.8.8.8", "172.32.0.1", "192.169.0.1", "0.0.0.0", "255.255.255.255", "100.128.0.1", "", "example.com", "10.1.2", "10.1.2.3.4", "010.1.2.3x"})
		CHECK(!SecureConnection::isLocalAddress(address));
	CHECK(SecureConnection::connect("8.8.8.8", 4225, "ABCDEFGH", VERSION, GUEST_LIMIT)->getError() == SecureConnection::Error::Address);
}

TEST(codes_are_random) {
	SecureListener first(0, VERSION, HOST_LIMIT), second(0, VERSION, HOST_LIMIT);
	CHECK_EQUAL(first.getCode().size(), size_t(8));
	CHECK(first.getCode() != second.getCode());
	CHECK(first.getCode().find_first_not_of("ABCDEFGHJKLMNPQRSTUVWXYZ23456789") == std::string::npos);
}

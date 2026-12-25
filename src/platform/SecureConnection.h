#pragma once

#include <chrono>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>

namespace platform {

/**
 * An encrypted connection between two devices of the same local network. It carries messages, in order.
 *
 * It uses TLS 1.3. The key comes from a short code that the players tell each other, together with an ephemeral key exchange, so who
 * does not know the code can neither join nor read or change anything. Nothing here waits for the network: `update` has to be called
 * regularly. None of it is an object of the garbage collector.
 */
class SecureConnection {
	friend class SecureListener;

public:
	enum class Error {
		None,
		Address, // Not an address of a local network
		Unreachable,
		Version, // The other side uses another version of the protocol.
		Code,
		Lost,
	};

	~SecureConnection();
	SecureConnection(const SecureConnection&) = delete;

	/**
	 * Begins to connect to a listener. The result is never null, but can already be closed.
	 * @param address An IPv4 address in numbers
	 * @param maxMessage The longest message that is accepted from the other side, in bytes
	 */
	static std::unique_ptr<SecureConnection> connect(const std::string& address, int port, const std::string& code, int version, size_t maxMessage);

	/** Whether this is the address of a device in a local network, and not in the internet. */
	static bool isLocalAddress(const std::string& address);
	/** The addresses of this device in its local networks. */
	static std::vector<std::string> getOwnAddresses();
	/** Random bytes that nobody can guess. */
	static std::vector<uint8_t> randomBytes(size_t count);
	/** A name for some bytes from which the bytes cannot be found, as 32 hexadecimal digits. */
	static std::string fingerprint(const std::vector<uint8_t>& bytes);

	/** Sends and receives what is possible without waiting. */
	void update();
	bool isOpen() const { return stage == Stage::Open; }
	bool isClosed() const { return stage == Stage::Closed; }
	/** Why it is closed. */
	Error getError() const { return error; }

	/** Puts a message into the queue. Returns false if it is closed or the queue is full. */
	bool send(const std::vector<uint8_t>& message);
	/** Takes the next message, also after the connection was closed. Returns false if there is none. */
	bool receive(std::vector<uint8_t>& message);
	/** The bytes that wait until the network can take them. */
	size_t getUnsentBytes() const { return outgoing.size() - sent; }
	/** Closes the connection after the messages in the queue, as far as they can be sent now. */
	void close();

private:
	struct Tls;
	enum class Stage { Connecting, Greeting, Handshake, Open, Closed };
	using Clock = std::chrono::steady_clock;

	int socket = -1;
	Stage stage = Stage::Connecting;
	Error error = Error::None;
	const bool isHost;
	const int version;
	const size_t maxMessage;
	std::string code;
	std::shared_ptr<Tls> tls;
	struct Session;
	std::unique_ptr<Session> session;
	Clock::time_point started = Clock::now(), lastReceived = Clock::now();
	std::vector<uint8_t> greeting; // What the host sends before the encryption: its version and the salt of the key
	size_t greeted = 0;
	std::vector<uint8_t> outgoing, incoming;
	size_t sent = 0, writing = 0;
	std::deque<std::vector<uint8_t>> messages;

	SecureConnection(bool isHost, int version, size_t maxMessage);
	void fail(Error error);
	void greet();
	void startHandshake();
	void handshake();
	void write();
	void read();
	void splitMessages();
};

/** Waits for connections, while a world is open to the local network. */
class SecureListener {
	int socket = -1;
	int port = 0;
	const int version;
	const size_t maxMessage;
	std::string code;
	std::vector<uint8_t> greeting;
	std::shared_ptr<SecureConnection::Tls> tls;
	std::vector<std::unique_ptr<SecureConnection>> waiting;
	SecureConnection::Clock::time_point pausedUntil {};

public:
	/** Opens a port and creates a new code. Port 0 takes any free one. */
	SecureListener(int port, int version, size_t maxMessage);
	~SecureListener();
	SecureListener(const SecureListener&) = delete;

	bool isOpen() const { return socket >= 0; }
	int getPort() const { return port; }
	const std::string& getCode() const { return code; }
	/** Goes on with the connections that did not prove yet that they know the code. */
	void update();
	/** Takes a connection that knows the code, or null. */
	std::unique_ptr<SecureConnection> accept();
};

} // namespace platform

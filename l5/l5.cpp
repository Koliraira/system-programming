#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
#include <map>
#include <mutex>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <string>
#include <algorithm>

// КРОССПЛАТФОРМЕННЫЕ ИНКЛЮДЫ
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <tlhelp32.h>
#pragma comment(lib, "ws2_32.lib")
#define CLOSE_SOCKET closesocket
#define SOCKET_TYPE SOCKET
#define INVALID_SOCKET_VAL INVALID_SOCKET
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <csignal>
#include <sys/wait.h>
#include <sys/types.h>
#define CLOSE_SOCKET close
#define SOCKET_TYPE int
#define INVALID_SOCKET_VAL -1
#endif

std::atomic<bool> g_running{true};

// КРОССПЛАТФОРМЕННАЯ ОБРАБОТКА СИГНАЛОВ
#ifdef _WIN32
BOOL WINAPI console_handler(DWORD signal)
{
	if (signal == CTRL_C_EVENT)
	{
		std::cout << "\nShutting down..." << std::endl;
		g_running = false;
	}
	return TRUE;
}
#else
void signal_handler(int signal)
{
	if (signal == SIGINT)
	{
		std::cout << "\nShutting down..." << std::endl;
		g_running = false;
	}
}
#endif

// КЛАСС ДЛЯ УПРАВЛЕНИЯ ПРОЦЕССАМИ
class ProcessManager
{
private:
	std::vector<DWORD> child_processes;
	std::mutex process_mutex;
	std::atomic<int> process_count{0};

public:
#ifdef _WIN32
	std::vector<PROCESS_INFORMATION> win_processes;
#endif

	// Создание дочернего процесса
	bool create_child_process(const std::string &command)
	{
		std::lock_guard<std::mutex> lock(process_mutex);

#ifdef _WIN32
		// Windows implementation
		STARTUPINFOA si;
		PROCESS_INFORMATION pi;

		ZeroMemory(&si, sizeof(si));
		si.cb = sizeof(si);
		ZeroMemory(&pi, sizeof(pi));

		// Создаем процесс
		if (!CreateProcessA(
				NULL,								// No module name
				const_cast<LPSTR>(command.c_str()), // Command line
				NULL,								// Process handle not inheritable
				NULL,								// Thread handle not inheritable
				FALSE,								// Set handle inheritance to FALSE
				0,									// No creation flags
				NULL,								// Use parent's environment block
				NULL,								// Use parent's starting directory
				&si,								// Pointer to STARTUPINFO structure
				&pi)								// Pointer to PROCESS_INFORMATION structure
		)
		{
			std::cerr << "CreateProcess failed (" << GetLastError() << ")" << std::endl;
			return false;
		}

		win_processes.push_back(pi);
		child_processes.push_back(pi.dwProcessId);
		process_count++;

		std::cout << "[PROCESS] Created child process PID: " << pi.dwProcessId
				  << " with command: " << command << std::endl;

#else
		// Linux implementation
		pid_t pid = fork();

		if (pid == 0)
		{
			// Child process
			execl("/bin/sh", "sh", "-c", command.c_str(), NULL);

			// If execl returns, there was an error
			std::cerr << "execl failed for command: " << command << std::endl;
			exit(1);
		}
		else if (pid > 0)
		{
			// Parent process
			child_processes.push_back(pid);
			process_count++;
			std::cout << "[PROCESS] Created child process PID: " << pid
					  << " with command: " << command << std::endl;
		}
		else
		{
			// Fork failed
			std::cerr << "Fork failed!" << std::endl;
			return false;
		}
#endif

		return true;
	}

	// Завершение всех дочерних процессов
	void terminate_all_children()
	{
		std::lock_guard<std::mutex> lock(process_mutex);

		std::cout << "[PROCESS] Terminating " << child_processes.size() << " child processes..." << std::endl;

#ifdef _WIN32
		// Windows termination
		for (auto &pi : win_processes)
		{
			TerminateProcess(pi.hProcess, 0);
			WaitForSingleObject(pi.hProcess, INFINITE);
			CloseHandle(pi.hProcess);
			CloseHandle(pi.hThread);
		}
		win_processes.clear();
#else
		// Linux termination
		for (auto pid : child_processes)
		{
			kill(pid, SIGTERM);

			// Wait for process to terminate
			int status;
			waitpid(pid, &status, 0);
		}
#endif

		child_processes.clear();
		process_count = 0;
	}

	// Получение информации о процессах
	void print_process_info()
	{
		std::lock_guard<std::mutex> lock(process_mutex);

		std::cout << "\n=== PROCESS INFORMATION ===" << std::endl;
		std::cout << "Total child processes: " << process_count << std::endl;

		if (child_processes.empty())
		{
			std::cout << "No child processes running." << std::endl;
			return;
		}

		std::cout << "Child process PIDs: ";
		for (size_t i = 0; i < child_processes.size(); ++i)
		{
			std::cout << child_processes[i];
			if (i < child_processes.size() - 1)
			{
				std::cout << ", ";
			}
		}
		std::cout << std::endl;
	}

	~ProcessManager()
	{
		terminate_all_children();
	}
};

// ДЕМОНСТРАЦИЯ СИНХРОНИЗАЦИИ
class SynchronizationDemo
{
private:
	std::mutex demo_mutex;
	std::atomic<int> counter{0};

public:
	// Демонстрация мьютексов
	void demo_mutex_sync(int iterations = 10)
	{
		std::cout << "\n=== MUTEX SYNCHRONIZATION DEMO ===" << std::endl;
		std::cout << "Starting " << iterations << " iterations with mutex protection" << std::endl;

		std::vector<std::thread> threads;
		counter = 0;

		for (int i = 0; i < 5; ++i)
		{
			threads.emplace_back([this, iterations, i]()
								 {
                for (int j = 0; j < iterations; ++j) {
                    {
                        std::lock_guard<std::mutex> lock(demo_mutex);
                        int old_val = counter++;
                        std::cout << "[Thread " << i << "] Counter: " << old_val << " -> " << counter << std::endl;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                } });
		}

		for (auto &t : threads)
		{
			t.join();
		}

		std::cout << "Final counter value: " << counter << std::endl;
		std::cout << "Expected value: " << 5 * iterations << std::endl;
		std::cout << "Sync " << (counter == 5 * iterations ? "SUCCESSFUL" : "FAILED") << std::endl;
	}

	// Демонстрация атомарных операций
	void demo_atomic_sync(int iterations = 10)
	{
		std::cout << "\n=== ATOMIC SYNCHRONIZATION DEMO ===" << std::endl;
		std::cout << "Starting " << iterations << " iterations with atomic operations" << std::endl;

		std::vector<std::thread> threads;
		std::atomic<int> atomic_counter{0};

		for (int i = 0; i < 5; ++i)
		{
			threads.emplace_back([&atomic_counter, iterations, i]()
								 {
                for (int j = 0; j < iterations; ++j) {
                    int old_val = atomic_counter++;
                    std::cout << "[Thread " << i << "] Atomic counter: " << old_val << " -> " << atomic_counter << std::endl;
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                } });
		}

		for (auto &t : threads)
		{
			t.join();
		}

		std::cout << "Final atomic counter value: " << atomic_counter << std::endl;
		std::cout << "Expected value: " << 5 * iterations << std::endl;
		std::cout << "Atomic sync " << (atomic_counter == 5 * iterations ? "SUCCESSFUL" : "FAILED") << std::endl;
	}
};

class ThreadPool
{
private:
	std::vector<std::thread> workers;
	std::atomic<bool> stop{false};

public:
	ThreadPool(size_t threads)
	{
		for (size_t i = 0; i < threads; ++i)
		{
			workers.emplace_back([this]
								 {
                while(!stop) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000000000000000000000));
                } });
		}
		std::cout << "ThreadPool initialized with " << threads << " workers" << std::endl;
	}

	~ThreadPool()
	{
		stop = true;
		for (auto &worker : workers)
		{
			if (worker.joinable())
				worker.join();
		}
		std::cout << "ThreadPool stopped" << std::endl;
	}
};

class ClientSession
{
private:
	SOCKET_TYPE client_socket;
	std::string client_ip;
	int client_id;

public:
	ClientSession(SOCKET_TYPE socket, const std::string &ip, int id)
		: client_socket(socket), client_ip(ip), client_id(id) {}

	void handle_client()
	{
		std::cout << "[SERVER] Client " << client_id << " connected from " << client_ip << std::endl;

		std::string welcome = "Welcome to Async Server! Client ID: " + std::to_string(client_id) +
							  "\nSend 'stats' for server info, 'time' for current time, 'quit' to disconnect\n";
		send(client_socket, welcome.c_str(), welcome.length(), 0);

		char buffer[1024];
		int total_messages = 0;

		while (g_running)
		{
			int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
			if (bytes_received <= 0)
				break;

			buffer[bytes_received] = '\0';
			std::string message(buffer);
			total_messages++;

			message.erase(std::remove(message.begin(), message.end(), '\n'), message.end());
			message.erase(std::remove(message.begin(), message.end(), '\r'), message.end());

			std::cout << "[SERVER] Client " << client_id << " sent: " << message << std::endl;

			std::string response;

			if (message == "stats")
			{
				response = "Server Statistics:\n";
				response += " - Your messages: " + std::to_string(total_messages) + "\n";
				response += " - Client IP: " + client_ip + "\n";
			}
			else if (message == "time")
			{
				auto now = std::chrono::system_clock::now();
				auto time_t = std::chrono::system_clock::to_time_t(now);
				std::tm tm;

#ifdef _WIN32
				localtime_s(&tm, &time_t);
#else
				localtime_r(&time_t, &tm);
#endif

				std::ostringstream time_ss;
				time_ss << "Current server time: " << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
				response = time_ss.str();
			}
			else if (message == "quit" || message == "exit")
			{
				response = "Goodbye!";
				send(client_socket, response.c_str(), response.length(), 0);
				break;
			}
			else
			{
				auto now = std::chrono::system_clock::now();
				auto time_t = std::chrono::system_clock::to_time_t(now);
				std::tm tm;

#ifdef _WIN32
				localtime_s(&tm, &time_t);
#else
				localtime_r(&time_t, &tm);
#endif

				std::ostringstream response_ss;
				response_ss << "Echo [" << std::put_time(&tm, "%H:%M:%S") << "]: " << message;
				response = response_ss.str();
			}

			send(client_socket, response.c_str(), response.length(), 0);
		}

		std::cout << "[SERVER] Client " << client_id << " disconnected" << std::endl;
		CLOSE_SOCKET(client_socket);
	}
};

class AsyncNetworkServer
{
private:
	SOCKET_TYPE server_socket;
	std::atomic<bool> running{false};
	std::vector<std::thread> client_threads;
	std::mutex clients_mutex;
	std::map<int, std::unique_ptr<ClientSession>> clients;
	int next_client_id{1};
	std::unique_ptr<ThreadPool> thread_pool;
	ProcessManager process_manager;

public:
	AsyncNetworkServer() : server_socket(INVALID_SOCKET_VAL) {}

	~AsyncNetworkServer()
	{
		stop();
	}

	bool initialize(int port)
	{
#ifdef _WIN32
		WSADATA wsaData;
		if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
		{
			std::cerr << "WSAStartup failed" << std::endl;
			return false;
		}
#endif

		server_socket = socket(AF_INET, SOCK_STREAM, 0);
		if (server_socket == INVALID_SOCKET_VAL)
		{
			std::cerr << "Socket creation failed" << std::endl;
			return false;
		}

		int opt = 1;
#ifdef _WIN32
		setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR,
				   reinterpret_cast<const char *>(&opt), sizeof(opt));
#else
		setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

		sockaddr_in server_addr{};
		server_addr.sin_family = AF_INET;
		server_addr.sin_addr.s_addr = INADDR_ANY;
		server_addr.sin_port = htons(port);

		if (bind(server_socket, reinterpret_cast<sockaddr *>(&server_addr),
				 sizeof(server_addr)) < 0)
		{
			std::cerr << "Bind failed on port " << port << std::endl;
			return false;
		}

		if (listen(server_socket, 5) < 0)
		{
			std::cerr << "Listen failed" << std::endl;
			return false;
		}

		thread_pool = std::make_unique<ThreadPool>(2);
		std::cout << "[SERVER] Initialized on port " << port << std::endl;
		return true;
	}

	void start()
	{
		running = true;
		std::cout << "[SERVER] Started. Waiting for connections..." << std::endl;
		std::cout << "[SERVER] Commands: 'stop', 'processes', 'sync', 'info'" << std::endl;

		std::thread accept_thread(&AsyncNetworkServer::accept_connections, this);

		std::string command;
		while (running && g_running)
		{
			std::cout << "[SERVER] > ";
			std::getline(std::cin, command);

			if (command == "stop")
			{
				std::cout << "[SERVER] Shutdown command received..." << std::endl;
				running = false;
				break;
			}
			else if (command == "processes")
			{
				demo_process_creation();
			}
			else if (command == "sync")
			{
				demo_synchronization();
			}
			else if (command == "info")
			{
				process_manager.print_process_info();
			}
		}

		if (accept_thread.joinable())
		{
			accept_thread.join();
		}

		stop();
	}

	void stop()
	{
		running = false;

		if (server_socket != INVALID_SOCKET_VAL)
		{
			CLOSE_SOCKET(server_socket);
			server_socket = INVALID_SOCKET_VAL;
		}

		{
			std::lock_guard<std::mutex> lock(clients_mutex);
			clients.clear();
		}

		for (auto &thread : client_threads)
		{
			if (thread.joinable())
				thread.join();
		}
		client_threads.clear();

		thread_pool.reset();

#ifdef _WIN32
		WSACleanup();
#endif

		std::cout << "[SERVER] Stopped" << std::endl;
	}

private:
	void accept_connections()
	{
		while (running && g_running)
		{
			sockaddr_in client_addr{};
#ifdef _WIN32
			int client_len = sizeof(client_addr);
#else
			socklen_t client_len = sizeof(client_addr);
#endif

			SOCKET_TYPE client_socket = accept(server_socket,
											   reinterpret_cast<sockaddr *>(&client_addr),
											   &client_len);

			if (client_socket == INVALID_SOCKET_VAL)
			{
				if (running)
				{
#ifdef _WIN32
					if (WSAGetLastError() != WSAEWOULDBLOCK)
#else
					if (errno != EWOULDBLOCK && errno != EAGAIN)
#endif
						std::cerr << "[SERVER] Accept failed" << std::endl;
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(100));
				continue;
			}

			char client_ip[INET_ADDRSTRLEN];
			inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, INET_ADDRSTRLEN);

			int client_id = next_client_id++;
			auto session = std::make_unique<ClientSession>(client_socket, client_ip, client_id);

			{
				std::lock_guard<std::mutex> lock(clients_mutex);
				clients[client_id] = std::move(session);
			}

			client_threads.emplace_back([this, client_id]
										{ handle_client_session(client_id); });
		}
	}

	void handle_client_session(int client_id)
	{
		std::unique_ptr<ClientSession> session;
		{
			std::lock_guard<std::mutex> lock(clients_mutex);
			auto it = clients.find(client_id);
			if (it != clients.end())
			{
				session = std::move(it->second);
				clients.erase(it);
			}
		}

		if (session)
		{
			session->handle_client();
		}
	}

	void demo_process_creation()
	{
		std::cout << "\n=== PROCESS CREATION DEMO ===" << std::endl;

#ifdef _WIN32
		// Windows commands
		process_manager.create_child_process("notepad");
		process_manager.create_child_process("calc");
#else
		// Linux commands
		process_manager.create_child_process("sleep 10");
		process_manager.create_child_process("xclock");
#endif

		process_manager.print_process_info();
	}

	void demo_synchronization()
	{
		SynchronizationDemo sync_demo;
		sync_demo.demo_mutex_sync(5);
		sync_demo.demo_atomic_sync(5);
	}
};

class NetworkClient
{
private:
	SOCKET_TYPE client_socket;
	std::atomic<bool> connected{false};
	std::string server_ip;
	int server_port;

public:
	NetworkClient(const std::string &ip, int port)
		: client_socket(INVALID_SOCKET_VAL), server_ip(ip), server_port(port) {}

	~NetworkClient()
	{
		disconnect();
	}

	bool connect_to_server()
	{
#ifdef _WIN32
		WSADATA wsaData;
		if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
		{
			std::cerr << "[CLIENT] WSAStartup failed" << std::endl;
			return false;
		}
#endif

		client_socket = socket(AF_INET, SOCK_STREAM, 0);
		if (client_socket == INVALID_SOCKET_VAL)
		{
			std::cerr << "[CLIENT] Socket creation failed" << std::endl;
			return false;
		}

		sockaddr_in server_addr{};
		server_addr.sin_family = AF_INET;
		server_addr.sin_port = htons(server_port);

		if (inet_pton(AF_INET, server_ip.c_str(), &server_addr.sin_addr) <= 0)
		{
			std::cerr << "[CLIENT] Invalid address: " << server_ip << std::endl;
			return false;
		}

		std::cout << "[CLIENT] Connecting to " << server_ip << ":" << server_port << "..." << std::endl;

		if (connect(client_socket, reinterpret_cast<sockaddr *>(&server_addr),
					sizeof(server_addr)) < 0)
		{
			std::cerr << "[CLIENT] Connection failed to " << server_ip << ":" << server_port << std::endl;
			return false;
		}

		connected = true;
		std::cout << "[CLIENT] Connected to server " << server_ip << ":" << server_port << std::endl;
		return true;
	}

	void disconnect()
	{
		connected = false;
		if (client_socket != INVALID_SOCKET_VAL)
		{
			CLOSE_SOCKET(client_socket);
			client_socket = INVALID_SOCKET_VAL;
		}

#ifdef _WIN32
		WSACleanup();
#endif
	}

	void send_message(const std::string &message)
	{
		if (!connected)
		{
			std::cerr << "[CLIENT] Not connected to server" << std::endl;
			return;
		}

		std::string msg_with_newline = message + "\n";
		int result = send(client_socket, msg_with_newline.c_str(), msg_with_newline.length(), 0);
		if (result < 0)
		{
			std::cerr << "[CLIENT] Send failed" << std::endl;
			connected = false;
			return;
		}
	}

	void start_receiving()
	{
		if (!connected)
			return;

		char buffer[1024];
		while (connected && g_running)
		{
			int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
			if (bytes_received <= 0)
			{
				std::cerr << "[CLIENT] Connection lost" << std::endl;
				connected = false;
				break;
			}

			buffer[bytes_received] = '\0';
			std::cout << buffer << std::endl;
		}
	}

	bool is_connected() const
	{
		return connected;
	}
};

class AsyncClient
{
private:
	NetworkClient client;
	std::thread receive_thread;
	std::atomic<bool> running{false};

public:
	AsyncClient(const std::string &ip, int port) : client(ip, port) {}

	~AsyncClient()
	{
		stop();
	}

	bool start()
	{
		if (!client.connect_to_server())
		{
			return false;
		}

		running = true;

		receive_thread = std::thread([this]
									 { client.start_receiving(); });

		return true;
	}

	void stop()
	{
		running = false;
		client.disconnect();

		if (receive_thread.joinable())
		{
			receive_thread.join();
		}
	}

	void send(const std::string &message)
	{
		client.send_message(message);
	}

	bool is_connected() const
	{
		return client.is_connected();
	}
};

void print_banner()
{
	std::cout << "=========================================" << std::endl;
	std::cout << "    Async Network Application" << std::endl;
	std::cout << "  + Process Synchronization Demo" << std::endl;
	std::cout << "      Cross-platform (Windows/Linux)" << std::endl;
	std::cout << "=========================================" << std::endl;
	std::cout << "Features:" << std::endl;
	std::cout << "  • Multi-threaded server" << std::endl;
	std::cout << "  • Process creation/termination" << std::endl;
	std::cout << "  • Mutex and atomic synchronization" << std::endl;
	std::cout << "  • Cross-platform process management" << std::endl;
	std::cout << "=========================================" << std::endl;
}

int main(int argc, char *argv[])
{
// КРОССПЛАТФОРМЕННАЯ НАСТРОЙКА СИГНАЛОВ
#ifdef _WIN32
	SetConsoleCtrlHandler(console_handler, TRUE);
#else
	std::signal(SIGINT, signal_handler);
#endif

	print_banner();

	// Автоматический выбор режима на основе аргументов
	std::string mode;
	if (argc > 1)
	{
		mode = argv[1];
	}
	else
	{
		std::cout << "Select mode:\n";
		std::cout << "1 - Server (listen on port 8080)\n";
		std::cout << "2 - Client (connect to localhost:8080)\n";
		std::cout << "3 - Process Demo Only\n";
		std::cout << "Your choice (1/2/3): ";
		std::getline(std::cin, mode);
	}

	if (mode == "1" || mode == "server")
	{
		// Режим сервера
		AsyncNetworkServer server;

		int port = 8080;
		if (argc > 2)
		{
			port = std::stoi(argv[2]);
		}

		if (!server.initialize(port))
		{
			std::cerr << "Failed to initialize server" << std::endl;
			return 1;
		}

		server.start();
	}
	else if (mode == "2" || mode == "client")
	{
		// Режим клиента (localhost)
		AsyncClient client("127.0.0.1", 8080);

		if (!client.start())
		{
			std::cerr << "Failed to connect to server" << std::endl;
			return 1;
		}

		std::cout << "\nClient started. Available commands:" << std::endl;
		std::cout << "  'stats' - get server statistics" << std::endl;
		std::cout << "  'time' - get server time" << std::endl;
		std::cout << "  'quit' or 'exit' - disconnect" << std::endl;
		std::cout << "Type your messages below:\n"
				  << std::endl;

		std::string input;
		while (client.is_connected() && g_running)
		{
			std::cout << "> ";
			std::getline(std::cin, input);

			if (input.empty())
				continue;

			client.send(input);

			if (input == "quit" || input == "exit")
			{
				std::this_thread::sleep_for(std::chrono::milliseconds(500));
				break;
			}
		}

		client.stop();
	}
	else if (mode == "3")
	{
		// Режим демонстрации процессов
		std::cout << "\n=== PROCESS SYNCHRONIZATION DEMO ===" << std::endl;

		ProcessManager process_manager;
		SynchronizationDemo sync_demo;

		// Демонстрация синхронизации
		sync_demo.demo_mutex_sync();
		sync_demo.demo_atomic_sync();

		// Демонстрация создания процессов
		std::cout << "\nCreating child processes..." << std::endl;
#ifdef _WIN32
		process_manager.create_child_process("notepad");
		process_manager.create_child_process("calc");
#else
		process_manager.create_child_process("sleep 5");
		process_manager.create_child_process("xclock");
#endif

		process_manager.print_process_info();

		std::cout << "\nPress Enter to terminate all child processes...";
		std::cin.get();

		std::cout << "Terminating processes..." << std::endl;
	}
	else
	{
		std::cout << "Invalid mode selected. Use:" << std::endl;
		std::cout << "  " << argv[0] << " 1          - Start server on port 8080" << std::endl;
		std::cout << "  " << argv[0] << " 2          - Start client to localhost:8080" << std::endl;
		std::cout << "  " << argv[0] << " 3          - Process synchronization demo" << std::endl;
		return 1;
	}

	std::cout << "Application finished" << std::endl;
	return 0;
}
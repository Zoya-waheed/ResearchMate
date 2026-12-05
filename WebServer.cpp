// Platform layer: Windows uses Winsock, Linux/macOS use POSIX sockets.
// These includes must come first (before ResearchMate.h pulls in "using namespace std").
#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #define NOMINMAX
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef SOCKET sock_t;
    #define INVALID_SOCK INVALID_SOCKET
    #define CLOSE_SOCKET closesocket
    #define SHUT_SEND SD_SEND
#else
    #include <sys/socket.h>
    #include <sys/time.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <signal.h>
    typedef int sock_t;
    #define INVALID_SOCK (-1)
    #define CLOSE_SOCKET close
    #define SHUT_SEND SHUT_WR
#endif

#include "WebServer.h"
#include "Api.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>

static bool endsWith(string s, string end) {
    if (s.size() < end.size()) return false;
    return s.substr(s.size() - end.size()) == end;
}

static string contentType(string path) {
    if (endsWith(path, ".html")) return "text/html; charset=utf-8";
    if (endsWith(path, ".css")) return "text/css; charset=utf-8";
    if (endsWith(path, ".js")) return "application/javascript; charset=utf-8";
    if (endsWith(path, ".svg")) return "image/svg+xml";
    return "application/octet-stream";
}

static bool readFile(string path, string& out) {
    ifstream file(path.c_str(), ios::binary);
    if (!file.is_open()) return false;
    ostringstream buffer;
    buffer << file.rdbuf();
    out = buffer.str();
    return true;
}

static void sendAll(sock_t fd, const string& data) {
    size_t sent = 0;
    while (sent < data.size()) {
        int n = (int)::send(fd, data.c_str() + sent, (int)(data.size() - sent), 0);
        if (n <= 0) return;
        sent += n;
    }
}

static void sendResponse(sock_t fd, int status, string type, string body) {
    string text = "OK";
    if (status == 400) text = "Bad Request";
    if (status == 404) text = "Not Found";

    string head = "HTTP/1.1 " + to_string(status) + " " + text + "\r\n";
    head += "Content-Type: " + type + "\r\n";
    head += "Content-Length: " + to_string(body.size()) + "\r\n";
    head += "Cache-Control: no-store\r\n";
    head += "Connection: close\r\n\r\n";
    sendAll(fd, head + body);
}

static int contentLength(string head) {
    string lower = toLower(head);
    size_t pos = lower.find("content-length:");
    if (pos == string::npos) return 0;
    return atoi(head.c_str() + pos + 15);
}

// Browsers sometimes open a connection and send nothing. Without a timeout
// that would freeze this single-threaded server, so give up after a few seconds.
static void setReadTimeout(sock_t fd, int seconds) {
#ifdef _WIN32
    DWORD ms = seconds * 1000;
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&ms, sizeof(ms));
#else
    timeval tv;
    tv.tv_sec = seconds;
    tv.tv_usec = 0;
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
}

static void handleClient(sock_t fd, ResearchMate& app) {
    setReadTimeout(fd, 5);

    string request = "";
    char buffer[4096];
    size_t headEnd = string::npos;

    while (request.size() < 65536) {
        int n = (int)::recv(fd, buffer, (int)sizeof(buffer), 0);
        if (n <= 0) break;
        request.append(buffer, n);
        headEnd = request.find("\r\n\r\n");
        if (headEnd != string::npos) {
            int length = contentLength(request.substr(0, headEnd));
            if (request.size() >= headEnd + 4 + length) break;
        }
    }
    if (headEnd == string::npos) return;

    string head = request.substr(0, headEnd);
    string body = request.substr(headEnd + 4);

    string firstLine = cutField(head, '\n');
    string method = cutField(firstLine, ' ');
    string target = cutField(firstLine, ' ');
    string path = cutField(target, '?');

    Params params;
    params.parse(target);
    if (method == "POST") params.parse(body);

    if (path.size() >= 5 && path.substr(0, 5) == "/api/") {
        int status = 200;
        string json = handleApi(app, path, params, status);
        sendResponse(fd, status, "application/json; charset=utf-8", json);
        return;
    }

    if (path == "/") path = "/index.html";
    if (path.find("..") != string::npos) {
        sendResponse(fd, 400, "text/plain", "Bad request");
        return;
    }

    string content;
    if (readFile("web" + path, content)) sendResponse(fd, 200, contentType(path), content);
    else sendResponse(fd, 404, "text/plain", "File not found: " + path);
}

// Opens the default browser once the server is listening (Windows and macOS).
static void openBrowser(int port) {
    string url = "http://127.0.0.1:" + to_string(port);
#ifdef _WIN32
    string command = "start \"\" " + url;
    system(command.c_str());
#elif defined(__APPLE__)
    string command = "open " + url + " >/dev/null 2>&1 &";
    system(command.c_str());
#else
    (void)url;   // Linux: open the address by hand
#endif
}

void runServer(ResearchMate& app, int port) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Could not start Winsock." << endl;
        return;
    }
#else
    signal(SIGPIPE, SIG_IGN);
#endif

    sock_t server = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCK) {
        cout << "Could not create socket." << endl;
        return;
    }

#ifndef _WIN32
    // Linux/macOS: allow quick restart. (On Windows this option behaves
    // differently and would let two programs share one port, so it is skipped.)
    int yes = 1;
    ::setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif

    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    address.sin_port = htons((unsigned short)port);
    for (int i = 0; i < 8; i++) address.sin_zero[i] = 0;

    if (::bind(server, (sockaddr*)&address, sizeof(address)) != 0) {
        cout << "Port " << port << " is busy. Try running with: --port 9000" << endl;
        CLOSE_SOCKET(server);
        return;
    }
    ::listen(server, 16);

    cout << "ResearchMate is running." << endl;
    cout << "Open http://localhost:" << port << " in your browser. Press Ctrl+C to stop." << endl;
    openBrowser(port);

    while (true) {
        sock_t client = ::accept(server, NULL, NULL);
        if (client == INVALID_SOCK) continue;
        handleClient(client, app);
        ::shutdown(client, SHUT_SEND);
        CLOSE_SOCKET(client);
    }
}
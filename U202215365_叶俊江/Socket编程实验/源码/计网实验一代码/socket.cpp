#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include "socket.h"

bool init_Socket() {
	//window socket async 异步启动套接字
	//param1: 请求的版本
	//param2: 传出的参数
	WSADATA wsadata;
	int rtn = WSAStartup(MAKEWORD(2, 2), &wsadata);
	if (rtn != 0) {
		printf("WSAStartup failed code %d", WSAGetLastError());	// 失败打印
		return false;
	}
	return false;
}

bool close_Socket() {
	int rtn = WSACleanup();
	if (rtn != 0) {
		printf("WSAclean failed code %d", WSAGetLastError());
		return false;
	}
	return false;
}

SOCKET createServerSocket(string webAddr, int webPort) {
	//创建空socket
	//param1:地址协议簇,ipv4、ipv6
	//param2:type,传输协议类型 流式套接字
	//param3:protocl 具体使用协议
	SOCKET fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (fd == INVALID_SOCKET) {
		err("socket");
		return false;
	}

	//给socket绑定ip地址和端口号
	sockaddr_in addr;
	addr.sin_family = AF_INET;	//与前面所创建的socket一致
	addr.sin_port = htons(webPort);	//通过端口
	addr.sin_addr.S_un.S_addr = inet_addr(webAddr.c_str());
	// htonl(INADDR_ANY);//inet_addr("127.0.0.1");

	if (SOCKET_ERROR == bind(fd, (LPSOCKADDR)&addr, sizeof(addr))) {
		err("bind");
		return false;
	}
	else {
		printf("bind successfully\n");
	}

	//监听电话
	//param2:可监听电话数
	listen(fd, 20);
	return fd;
}


SOCKET createClientSocket(const char* ip) {
	//创建空socket
	//param1:地址协议簇, ipv4, ipv6
	//param2:type ,传输协议类型, 流式套接字
	//param3:protocl 具体使用协议
	SOCKET fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd == INVALID_SOCKET) {
		err("socket");
		return false;
	}

	//与服务器建立连接
	sockaddr_in addr;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.S_un.S_addr = inet_addr(ip);

	if (INVALID_SOCKET == connect(fd, (sockaddr*)&addr, sizeof(addr))) {
		err("connect");
		return false;
	}
	else {
		printf("connect successfully\n");
	}
	return fd;
}

void getAddr(string& addr, int& po, string& document_root) {
	cout << "请输出web服务器监听地址" << endl;
	cin >> addr;
	cout << "请输入端口号" << endl;
	cin >> po;
	cout << "请输入目录地址" << endl;
	cin >> document_root;
}

void ioct(SOCKET& fd) {
	u_long blockMode = 1;
	if (ioctlsocket(fd, FIONBIO, &blockMode) == SOCKET_ERROR) {
		//FIONBIO:允许或者禁止套接口s的非阻塞模式
		err("ioctlsocket");
	}
}

void send_message(SOCKET& sessionSocket, string recvbuf, string path) {
	string filename, contentType;
	int l = 0;
	while (recvbuf[l] != ' ')	l++;
	int r = l + 1;
	while (recvbuf[r] != ' ') r++;
	filename = recvbuf.substr(l + 1, r - l - 1);
	string newpath = path + filename;

	//打印命令行
	int pos = 0;
	while (recvbuf[pos] != '\r')	pos++;
	cout << "http请求命令为 " << recvbuf.substr(0, pos) << endl;

	ifstream file(newpath, ios::binary);
	if (!file.is_open()) {
		//文件未找到，404错误
		printf("cannot found the file...\n");
		std::string errorResp = "HTTP/1.1 404 Not Found\r\n";
		errorResp.append("Content-Type: text/html\r\n");
		errorResp.append("Content-Length: 23\r\n\r\n");
		errorResp.append("<h1>404 Not Found</h1>");
		send(sessionSocket, errorResp.c_str(), errorResp.length(), 0);
		return;
	}

	//获取文件内容
	std::ostringstream buffer;
	buffer << file.rdbuf();
	std::string content = buffer.str();
	file.close();

	if (filename.ends_with("html")) {
		contentType = "text/html; charset=UTF-8";
	}
	else if (filename.ends_with("jpg")) {
		contentType = "image/jpg";
	}
	else if (filename.ends_with("png")){
		contentType = "image/png";
	}
	else{
		contentType = "application/octet-stream";\
	}

	//构建http响应
	string resp;
	resp.append("HTTP/1.1 200 OK\r\n")
		.append("Server: VerySimpleServer\r\n")
		.append("Content-Type: ").append(contentType).append("\r\n")
		.append("Content-Length: ").append(std::to_string(content.length())).append("\r\n")
		.append("\r\n")
		.append(content);

	int rtn = send(sessionSocket, resp.c_str(), resp.length(), 0);
	if (rtn > 0) {
		printf("Send %d bytes to client:%s\n", rtn, resp.c_str());
	}
}

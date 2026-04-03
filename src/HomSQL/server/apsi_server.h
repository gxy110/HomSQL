#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <nlohmann/json.hpp>

using namespace std;

class APSIServer
{
    public:
        pid_t child_pid;
        void run_apsi_server();

    private:
        std::string logFile;
        std::string threads;
        std::string silent;
        std::string logLevel;
        std::string dbFile;
        std::string paramsFile;
        std::string port;
        std::string nonceByteCount;
        std::string compress;
};

void APSIServer::run_apsi_server()
{
    std::string sender_cli_path = "../../src/HomSQL/server/sender_cli";

    // 读取 JSON 文件
    std::string configFile = "../../src/HomSQL/server/apsi_server_config.json";
    std::ifstream file(configFile);
    if (!file.is_open()) {
        std::cerr << "Error opening JSON file: " << configFile << std::endl;
        return;
    }

    // 解析 JSON 数据
    nlohmann::json config;
    file >> config;

    // 获取配置信息。参数具体含义见APSI库的文档。
    logFile = config.value("logFile", "");
    threads = config.value("threads", "");
    silent = config.value("silent", "");
    logLevel = config.value("logLevel", "");
    dbFile = config.value("dbFile", "");
    paramsFile = config.value("paramsFile", "");
    port = config.value("port", "");
    nonceByteCount = config.value("nonceByteCount", "");
    compress = config.value("compress", "");

    // 创建子进程
    child_pid = fork();

    if (child_pid == 0) {
        // 在子进程中创建新会话并将子进程放入后台
        setsid();

        // 子进程中执行receiver_cli
        char* args[18];
        int arg_count = 0;

        args[arg_count++] = strdup(sender_cli_path.c_str());

        if (!logFile.empty()) {
            args[arg_count++] = strdup("-f");
            args[arg_count++] = strdup(logFile.c_str());
        }

        if (!threads.empty()) {
            args[arg_count++] = strdup("-t");
            args[arg_count++] = strdup(threads.c_str());
        }

        if (!silent.empty() && silent == "true") {
            args[arg_count++] = strdup("-s");
        }

        if (!logLevel.empty()) {
            args[arg_count++] = strdup("-l");
            args[arg_count++] = strdup(logLevel.c_str());
        }

        if (!dbFile.empty()) {
            args[arg_count++] = strdup("-d");
            args[arg_count++] = strdup(dbFile.c_str());
        }

        if (!paramsFile.empty()) {
            args[arg_count++] = strdup("-p");
            args[arg_count++] = strdup(paramsFile.c_str());
        }

        if (!port.empty()) {
            args[arg_count++] = strdup("--port");
            args[arg_count++] = strdup(port.c_str());
        }

        if (!nonceByteCount.empty()) {
            args[arg_count++] = strdup("-n");
            args[arg_count++] = strdup(nonceByteCount.c_str());
        }

        if (!compress.empty() && compress == "true") {
            args[arg_count++] = strdup("-c");
        }

        args[arg_count] = nullptr;

        execvp(sender_cli_path.c_str(), args);

        // 如果execvp失败，输出错误消息
        std::cerr << "Fail to execute receiver_cli" << std::endl;
        exit(1);
    } else if (child_pid > 0) {
        // 父进程不等待子进程完成
    } else {
        std::cerr << "Unable to create a child process." << std::endl;
    }
}
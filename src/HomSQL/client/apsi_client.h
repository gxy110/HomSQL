#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <nlohmann/json.hpp>

using namespace std;

class APSIClient
{
    public:
        void run_apsi_client();

    private:
        std::string logFile;
        std::string threads;
        std::string silent;
        std::string logLevel;
        std::string queryFile;
        std::string outFile;
        std::string ipAddr;
        std::string port;
};

void APSIClient::run_apsi_client()
{
    std::string receiver_cli_path = "../../src/HomSQL/client/receiver_cli";  

    // 读取 JSON 文件
    std::string configFile = "../../src/HomSQL/client/apsi_client_config.json";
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
    queryFile = config.value("queryFile", "");
    outFile = config.value("outFile", "");
    ipAddr = config.value("ipAddr", "");
    port = config.value("port", "");

    // 创建子进程
    pid_t child_pid = fork();

    if (child_pid == 0) {
        // 子进程中执行receiver_cli
        char* args[17];
        int arg_count = 0;

        args[arg_count++] = strdup(receiver_cli_path.c_str());
        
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

        if (!queryFile.empty()) {
            args[arg_count++] = strdup("-q");
            args[arg_count++] = strdup(queryFile.c_str());
        }

        if (!outFile.empty()) {
            args[arg_count++] = strdup("-o");
            args[arg_count++] = strdup(outFile.c_str());
        }

        if (!ipAddr.empty()) {
            args[arg_count++] = strdup("-a");
            args[arg_count++] = strdup(ipAddr.c_str());
        }

        if (!port.empty()) {
            args[arg_count++] = strdup("--port");
            args[arg_count++] = strdup(port.c_str());
        }

        args[arg_count] = nullptr;

        execvp(receiver_cli_path.c_str(), args);

        // 如果execvp失败，输出错误消息
        std::cerr << "Fail to execute receiver_cli" << std::endl;
        exit(1);
    } else if (child_pid > 0) {
        // 父进程等待子进程完成
        int status;
        waitpid(child_pid, &status, 0);

        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            std::cout << "    receiver_cli done." << std::endl;
        } else {
            std::cerr << "    receiver_cli failed!" << std::endl;
        }
    } else {
        std::cerr << "Unable to create a child process." << std::endl;
    }
}
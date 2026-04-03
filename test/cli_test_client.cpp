#include <iostream>
#include <string>
#include <cstring>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
    std::string logFile, threads, silent, logLevel, queryFile, outFile, ipAddr, port;
    threads = "1";
    queryFile = "../../test/apsi_cli/query.csv";
    // 提示用户输入参数
    // std::cout << "Enter the logFile path (or leave empty for default): ";
    // std::getline(std::cin, logFile);

    // std::cout << "Enter the number of threads (or leave empty for default): ";
    // std::getline(std::cin, threads);

    // std::cout << "Enter 'true' for silent or 'false' for not silent (or leave empty for default): ";
    // std::getline(std::cin, silent);

    // std::cout << "Enter the log level (all, debug, info, warning, error, off, or leave empty for default): ";
    // std::getline(std::cin, logLevel);

    // std::cout << "Enter the queryFile path (or leave empty for default): ";
    // std::getline(std::cin, queryFile);
    
    // std::cout << "Enter the outFile path (or leave empty for default): ";
    // std::getline(std::cin, outFile);
    
    // std::cout << "Enter the ipAddr (or leave empty for default): ";
    // std::getline(std::cin, ipAddr);
    
    // std::cout << "Enter the port (or leave empty for default): ";
    // std::getline(std::cin, port);

    // 创建子进程
    pid_t child_pid = fork();

    if (child_pid == 0) {
        // 子进程中执行receiver_cli
        const char* receiver_cli_path = "../../test/apsi_cli/receiver_cli";  // 假设receiver_cli的可执行文件路径
        char* args[17];
        int arg_count = 0;

        args[arg_count++] = strdup(receiver_cli_path);
        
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

        execvp(receiver_cli_path, args);

        // 如果execvp失败，输出错误消息
        std::cerr << "Fail to execute receiver_cli" << std::endl;
        exit(1);
    } else if (child_pid > 0) {
        // 父进程等待子进程完成
        int status;
        waitpid(child_pid, &status, 0);

        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            std::cout << "receiver_cli done." << std::endl;
        } else {
            std::cerr << "receiver_cli failed!" << std::endl;
        }
    } else {
        std::cerr << "Unable to create a child process." << std::endl;
    }

    return 0;
}

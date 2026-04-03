#include <iostream>
#include <string>
#include <cstring>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
    std::string logFile, threads, silent, logLevel, dbFile, paramsFile, port, nonceByteCount, compress;
    threads = "1";
    //dbFile = "/HOMSQL/test/apsi_cli/db.csv";
    dbFile = "../../test/data/csv/server_id_500.csv";
    paramsFile = "../../test/parameters/1M-256.json";
    compress = "true";

    // 提示用户输入参数
    // std::cout << "Enter the logFile path (or leave empty for default): ";
    // std::getline(std::cin, logFile);

    // std::cout << "Enter the number of threads (or leave empty for default): ";
    // std::getline(std::cin, threads);

    // std::cout << "Enter 'true' for silent or 'false' for not silent (or leave empty for default): ";
    // std::getline(std::cin, silent);

    // std::cout << "Enter the log level (all, debug, info, warning, error, off, or leave empty for default): ";
    // std::getline(std::cin, logLevel);

    // std::cout << "Enter the dbFile path (or leave empty for default): ";
    // std::getline(std::cin, dbFile);
    
    // std::cout << "Enter the paramsFile path (or leave empty for default): ";
    // std::getline(std::cin, paramsFile);
    
    // std::cout << "Enter the port (or leave empty for default): ";
    // std::getline(std::cin, port);

    // std::cout << "Enter the nonceByteCount (or leave empty for default): ";
    // std::getline(std::cin, nonceByteCount);

    // std::cout << "Enter 'true' for compress or 'false' for no compress (or leave empty for default): ";
    // std::getline(std::cin, compress);

    // 创建子进程
    pid_t child_pid = fork();

    if (child_pid == 0) {
        // 子进程中执行sender_cli
        const char* sender_cli_path = "../../test/apsi_cli/sender_cli"; 
        char* args[18];
        int arg_count = 0;

        args[arg_count++] = strdup(sender_cli_path);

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

        // char* args2[3];
        // args2[0] = strdup(sender_cli_path); // 设置可执行文件路径
        // args2[1] = strdup("--version");      // 设置命令行参数
        // args2[2] = nullptr;

        execvp(sender_cli_path, args);


        // 如果execvp失败，输出错误消息
        std::cerr << "无法执行sender_cli" << std::endl;
        exit(1);
    } else if (child_pid > 0) {
        // 父进程等待子进程完成
        int status;
        waitpid(child_pid, &status, 0);

        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            std::cout << "sender_cli done." << std::endl;
        } else {
            std::cerr << "sender_cli failed!" << std::endl;
        }
    } else {
        std::cerr << "Unable to create a child process." << std::endl;
    }

    return 0;
}

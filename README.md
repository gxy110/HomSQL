项目简介：  HomSQL 拟基于HE3DB实现同态数据查询系统，理想的效果是客户端只需要输入sql语句和加解密，服务端做同态计算。
           分为联合查询（明密）和外包查询（密密）两种业务场景。

实现思路：  先利用APSI实现inner join合表，再在合表上做select查询需要的列，最后where过滤符合条件的行。

目前进度：  明密查询实现select和inner join。

简要说明：   select支持选出单独列或给出运算式；运算式支持明密加减乘混合计算，可以带括号（具体要求见select_test.cpp注释）。
            inner join的详细说明见inner_join_test_server.cpp注释，给出了保护交集隐私的思路。目前测试文件是客户端直接把明文交集发给服务端。

项目结构：
    build：用于编译
    src：源代码
    test：测试文件
    thirdparty：第三方库

源文件说明：
    /HOMSQL/src/HomSQL/client：
        apsi_client_config.json：APSI客户端参数配置文件
        apsi_client.h：定义APSIClient类，可以调用receiver_cli
        sql_client.h：定义SQLClient类（功能包括密钥生成、ckks加解密、join预处理）
        sql_client.cpp：SQLClient类中方法的实现

    /HOMSQL/src/HomSQL/server：
        apsi_server_config.json：APSI服务端参数配置文件
        apsi_server.h：定义APSIServer类，可以调用sender_cli
        sql_server.h：定义SQLServer类（功能sql语句解析、select计算）
        sql_server.cpp：SQLServer类中方法的实现

    /HOMSQL/src/HomSQL/common:
        config.h：定义Config结构体，用于配置各种路径、地址、表前缀参数
        config.txt：配置具体参数
        params.h：定义SQLParams类，暂时是写死的ckks参数

    /HOMSQL/src/HomSQL/utils：
        crypto_utils.h：定义了用tfhe加密表的函数
        crypto_utils.cpp：上述函数的实现
        data_struct.h：定义了表的结构，明密文列&表、明密合表结构
        file_utils.h：定义了各种文件操作相关的函数
        file_utils.cpp：上述函数的实现
        networking.h：定义了网络通信相关函数
        networking.cpp：上述函数的实现

测试文件说明：
    /HOMSQL/test/apsi_cli：APSI库提供的直接使用的测试文件，可以单独测试APSI
    /HOMSQL/test/data：存放查询过程中的中间文件，明文数据都在csv文件夹下
    /HOMSQL/test/parameters：APSI需要的推荐参数json文件
    /HOMSQL/test/ssh_keys：测试用的ssh密钥文件
    # 以下测试文件中涉及双端交互的需要开两个bash，一个先运行server的，另一个再运行client的
    ckks_test_client.cpp：客户端测试，模拟发送sql语句，等待加密结果返回并解密
    ckks_test_server.cpp：服务端测试，接收加密结果并解密
    ckks_test.cpp：对ckks使用的简单说明
    cli_test_client.cpp：客户端APSI测试
    cli_test_server.cpp：服务端APSI测试
    # inner join的测试可以不用看，当前方案不能保护交集隐私
    inner_join_test_client.cpp：客户端明密inner join测试
    inner_join_test_server.cpp：服务端明密inner join测试
    select_test.cpp：单独的select测试

FROM ubuntu:22.04
ARG HOMSQL_HOME=/HOMSQL
#install build dependencies
RUN apt-get update
# RUN sed -i 's/archive.ubuntu.com/mirrors.aliyun.com/g' /etc/apt/sources.list
# RUN sed -i 's/security.ubuntu.com/mirrors.aliyun.com/g' /etc/apt/sources.list
# RUN DEBIAN_FRONTEND=noninteractive apt-get install -y build-essential g++-10  apt-utils ca-certificates git cmake libgmp-dev nlohmann-json3-dev libboost-all-dev --fix-missing

RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y build-essential
RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y g++-10
RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y apt-utils
RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y ca-certificates
RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y git
RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y cmake
RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y libgmp-dev
RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y nlohmann-json3-dev
RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y libboost-all-dev
RUN DEBIAN_FRONTEND=noninteractive apt-get update -y && apt-get install -y openssh-server


# 配置 SSH
COPY . ${HOMSQL_HOME}
RUN mkdir /var/run/sshd
RUN mkdir -p /.ssh && touch /.ssh/authorized_keys
COPY test/ssh_keys/client_key.pub /.ssh/client_key.pub
RUN cat /.ssh/client_key.pub >> /.ssh/authorized_keys
COPY test/ssh_keys/server_key.pub /.ssh/server_key.pub
RUN cat /.ssh/server_key.pub >> /.ssh/authorized_keys
RUN chmod 600 /.ssh/authorized_keys

# Build HOMSQL
RUN mkdir ${HOMSQL_HOME}/build
WORKDIR ${HOMSQL_HOME}/build
RUN cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++-10 -DSEAL_THROW_ON_TRANSPARENT_CIPHERTEXT=OFF && make -j4

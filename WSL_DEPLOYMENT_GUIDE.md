# RaBitQ-Library WSL 部署指南

本指南将帮助你在 Windows Subsystem for Linux (WSL) 环境中部署和运行 RaBitQ-Library。

## 前置要求

1. **安装 WSL 2**
   - 在 PowerShell (管理员) 中运行：
     ```powershell
     wsl --install
     ```
   - 或使用：
     ```powershell
     wsl --install -d Ubuntu-22.04
     ```

2. **确保 WSL 已启动**
   ```powershell
   wsl --list --verbose
   ```

## 步骤 1: 在 WSL 中克隆仓库

打开 WSL 终端（Ubuntu），执行：

```bash
# 进入用户主目录
cd ~

# 克隆你的 GitHub 仓库
git clone git@github.com:qweasd123-12/vector-processing.git
cd vector-processing

# 切换到 RaBitQ 分支或直接进入 RaBitQ-Library 目录
# 如果使用之前推送的 rabitq-main 分支：
git checkout rabitq-main

# 或者如果 RaBitQ-Library 作为子目录存在：
cd RaBitQ-Library
```

## 步骤 2: 安装依赖

在 WSL 中安装必要的编译工具和库：

```bash
# 更新包管理器
sudo apt update

# 安装基础编译工具
sudo apt install -y build-essential cmake git

# 安装 OpenMP 支持（RaBitQ 需要）
sudo apt install -y libomp-dev

# 安装 Python 3 和 pip（用于运行聚类脚本）
sudo apt install -y python3 python3-pip

# 安装 NumPy（Python 脚本需要）
pip3 install numpy
```

## 步骤 3: 编译 RaBitQ-Library

```bash
# 进入项目目录
cd ~/vector-processing/RaBitQ-Library
# 或者如果使用 rabitq-main 分支，直接在项目根目录

# 创建构建目录
mkdir -p build bin
cd build

# 配置 CMake
cmake ..

# 编译（使用多线程加速）
make -j$(nproc)
```

编译成功后，可执行文件会在 `bin/` 目录下：
- `symqg_indexing`
- `symqg_querying`
- `ivf_rabitq_indexing`
- `ivf_rabitq_querying`
- `hnsw_rabitq_indexing`
- `hnsw_rabitq_querying`

## 步骤 4: 下载测试数据集（可选）

如果你想运行示例，需要下载测试数据集：

```bash
# 创建数据目录
mkdir -p data/gist
cd data/gist

# 下载 GIST 数据集
wget ftp://ftp.irisa.fr/local/texmex/corpus/gist.tar.gz

# 解压
tar -xzvf gist.tar.gz

# 返回项目根目录
cd ../../..
```

## 步骤 5: 运行示例

### 示例 1: SymQG 索引和查询

```bash
# 构建索引
./bin/symqg_indexing ./data/gist/gist_base.fvecs 32 400 ./data/gist/symqg_32.index

# 查询
./bin/symqg_querying ./data/gist/symqg_32.index ./data/gist/gist_query.fvecs ./data/gist/gist_groundtruth.ivecs
```

### 示例 2: RaBitQ + IVF

```bash
# 首先进行聚类（使用 Python 脚本）
python3 ./python/ivf.py ./data/gist/gist_base.fvecs 4096 ./data/gist/gist_centroids_4096.fvecs ./data/gist/gist_clusterids_4096.ivecs

# 构建索引
./bin/ivf_rabitq_indexing ./data/gist/gist_base.fvecs ./data/gist/gist_centroids_4096.fvecs ./data/gist/gist_clusterids_4096.ivecs 3 ./data/gist/ivf_4096_3.index

# 查询
./bin/ivf_rabitq_querying ./data/gist/ivf_4096_3.index ./data/gist/gist_query.fvecs ./data/gist/gist_groundtruth.ivecs
```

### 示例 3: RaBitQ + HNSW

```bash
# 首先进行聚类
python3 ./python/ivf.py ./data/gist/gist_base.fvecs 16 ./data/gist/gist_centroids_16.fvecs ./data/gist/gist_clusterids_16.ivecs

# 构建索引
./bin/hnsw_rabitq_indexing ./data/gist/gist_base.fvecs ./data/gist/gist_centroids_16.fvecs ./data/gist/gist_clusterids_16.ivecs 16 200 5 ./data/gist/hnsw_5.index

# 查询
./bin/hnsw_rabitq_querying ./data/gist/hnsw_5.index ./data/gist/gist_query.fvecs ./data/gist/gist_groundtruth.ivecs
```

## 步骤 6: 使用你自己的数据

如果你有类似 deep1m 的数据集，可以这样使用：

```bash
# 假设你的数据在 data/deep1m/ 目录下
# 1. 使用 IOManager 读取数据（需要修改示例代码以支持你的数据格式）

# 2. 或者将数据转换为 .fvecs 格式

# 3. 运行索引构建和查询
./bin/symqg_indexing ./data/deep1m/deep1m_base.fvecs 32 400 ./data/deep1m/symqg_32.index
./bin/symqg_querying ./data/deep1m/symqg_32.index ./data/deep1m/deep1m_query.fvecs ./data/deep1m/deep1m_gt.ivecs
```

## 常见问题

### 1. 编译错误：找不到 OpenMP

```bash
sudo apt install -y libomp-dev
```

### 2. Python 脚本报错：找不到 numpy

```bash
pip3 install numpy
```

### 3. 权限问题

```bash
# 确保可执行文件有执行权限
chmod +x bin/*
```

### 4. 内存不足

如果数据集很大，可能需要增加 WSL 的内存限制。编辑 `%USERPROFILE%\.wslconfig`（Windows 路径）：

```ini
[wsl2]
memory=8GB
processors=4
```

然后重启 WSL：
```powershell
wsl --shutdown
```

## 性能优化建议

1. **使用 Release 模式编译**（CMakeLists.txt 中已包含 `-Ofast`）
2. **使用多线程编译**：`make -j$(nproc)`
3. **调整 OpenMP 线程数**：
   ```bash
   export OMP_NUM_THREADS=4
   ```

## 参考资源

- RaBitQ 论文：https://arxiv.org/abs/2409.09913
- 项目文档：查看 `docs/` 目录
- GitHub 仓库：https://github.com/VectorDB-NTU/RaBitQ-Library

## 下一步

- 阅读 `docs/` 目录下的详细文档
- 查看 `sample/` 目录下的示例代码
- 根据你的需求修改参数和配置


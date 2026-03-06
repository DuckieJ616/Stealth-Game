# 部署说明

## 本地 Docker 运行

在项目根目录执行：

```bash
docker build -t snake-arena:latest .
docker run -d -p 8080:8080 -p 9000:9000 --name snake-arena snake-arena:latest
```

或使用 compose：

```bash
docker compose -f deploy/docker-compose.yml up -d
```

## CI/CD（GitHub Actions）

- 推送到 `main` / `master` 会触发：编译、打 Docker 镜像、推送到 GitHub Container Registry (ghcr.io)。
- 首次使用需在仓库 Settings → Actions → General 中允许 workflow 写入 packages。
- 镜像名：`ghcr.io/<你的用户名>/snake-arena:latest`（替换为你的 GitHub 用户名或组织）。

## 部署到 EC2

1. 在 EC2 上安装 Docker（Amazon Linux 2 示例）：
   ```bash
   sudo yum update -y && sudo yum install -y docker && sudo systemctl start docker && sudo usermod -aG docker ec2-user
   ```
2. 本机配置 SSH 到 EC2，并设置环境变量后执行：
   ```bash
   export EC2_HOST=ec2-user@<EC2 公网 IP>
   export IMAGE=ghcr.io/<你的用户名>/snake-arena:latest
   chmod +x deploy/ec2-deploy.sh
   ./deploy/ec2-deploy.sh
   ```
3. 在安全组中放行 8080（HTTP）和 9000（WebSocket）。

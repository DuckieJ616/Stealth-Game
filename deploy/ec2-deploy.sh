#!/usr/bin/env bash
# 在 EC2 上拉取最新镜像并重启容器。
# 用法: ./ec2-deploy.sh
# 需要: 本机已配置 SSH 到 EC2，且 EC2 上已安装 Docker。
#
# 环境变量（或改为你的值）:
#   EC2_HOST=ec2-user@<your-ec2-ip>
#   IMAGE=ghcr.io/<your-org>/snake-arena:latest

set -e
EC2_HOST="${EC2_HOST:-ec2-user@localhost}"
IMAGE="${IMAGE:-ghcr.io/YOUR_ORG/snake-arena:latest}"
CONTAINER_NAME="${CONTAINER_NAME:-snake-arena}"

echo "Deploying $IMAGE to $EC2_HOST ..."
ssh "$EC2_HOST" "
  docker pull $IMAGE
  docker stop $CONTAINER_NAME 2>/dev/null || true
  docker rm $CONTAINER_NAME 2>/dev/null || true
  docker run -d --name $CONTAINER_NAME -p 8080:8080 -p 9000:9000 \
    -e HTTP_PORT=8080 -e WS_PORT=9000 \
    $IMAGE
  docker ps
"
echo "Done."

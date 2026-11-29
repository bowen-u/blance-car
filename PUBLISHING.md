# Publish to GitHub

目标公开仓库：

```text
https://github.com/bowen-u/blance-car
```

## 推荐仓库信息

```text
Repository name: balance-robot
Description: STM32 two-wheel balance robot with custom PCB, cascade PID and hardware incident notes
Visibility: Public
Topics: stm32, stm32f103, balance-robot, pid, mpu6050, tb6612, embedded, pcb, easyeda
```

## 使用网页上传

1. 在 GitHub 新建名为 `balance-robot` 的空仓库。
2. 不要勾选自动生成 README、LICENSE 或 `.gitignore`。
3. 将本目录中的文件上传到仓库根目录。
4. 确认 GitHub 已识别 `README.md`、`LICENSE` 和 `.gitignore`。

## 使用 Git 命令

安装 Git 后在仓库目录执行：

```bash
git init
git add .
git commit -m "Initial balance robot project"
git branch -M main
git remote add origin https://github.com/<your-name>/balance-robot.git
git push -u origin main
```

也可以使用 GitHub CLI：

```bash
gh repo create balance-robot --public --source=. --remote=origin --push
```

## 上传前

- 确认没有提交手机号、收件地址、电商订单截图或 EasyEDA 账号信息。
- 确认 Gerber ZIP 是准备公开的版本。
- 本地重新运行 `python tools/check_repo.py`。
- 在 Keil 打开 `firmware/BalanceCar.uvprojx` 并执行一次 Rebuild。

# 04 · 在 VS Code 里开发并提交

> 目标：**不离开 VS Code 就能改代码、跑主机校验、把改动提交到本地 git 仓库**。
> 仓库已经带好 `.vscode/`（设置 + 任务 + 推荐扩展）和 `tools/gen_compile_commands.py`（给 clangd 生成编译数据库），不用自己配。

## 1. 打开仓库

VS Code → 文件 → **打开文件夹** → 选 `RM2027-EC` 仓库根目录（里面能看到 `Middleware/`、`.vscode/` 的那一层）。
第一次打开时右下角如果弹「是否信任此文件夹的作者」，选**信任**（不信任会禁用任务和 git 钩子提示）。

推荐装一下 clangd 扩展（`llvm-vs-code-extensions.vscode-clangd`），装完会提示，点是即可。
第一次用它先跑一下 `python tools/gen_compile_commands.py`（或命令面板 → `Tasks: Run Task` → 「IntelliSense：生成 compile_commands.json」）：
它会按 `host_check.sh` / `mw_check.sh` 的同一套参数在仓库根目录生成 `compile_commands.json`（在本机才有的文件，已被忽略、不进仓库），
clangd 靠它知道 `Middleware/`、`Tests/hal_mock/` 的头文件路径，跳转和补全才会准。
`.vscode/settings.json` 里已经给 clangd 配了 `--query-driver=**`，它会自动向 `g++` 问标准库路径，不用手填 MinGW 目录。
以后新增了 `.c` / `.cpp` 模块，重跑一次生成脚本即可。

## 2. 改完代码 → 直接在 VS Code 里提交到本地仓库

Git 全流程都在左侧 **源代码管理**（图标像分叉的树；快捷键 `Ctrl+Shift+G`）：

1. **看改动**：改过的文件会出现在「更改」下面，点文件名能看左右对比，确认没有顺手改到别人的模块。
2. **暂存**：鼠标移到要提交的文件上，点 `+`（暂存更改）。只想提交一部分就先别点其他文件。
3. **写 message**：在上面的输入框按仓库规范写，格式 `类型(范围): 做了什么，结果如何`：
   - `feat(middleware): 加视觉链路 18 字节帧的解析`
   - `fix(pid): 修积分饱和，100rpm 阶跃不再超调 18%`
   - `docs(reference): 补充同济参考代码的来源说明`
4. **提交**：点输入框上方的 **✓ 提交**（或 `Ctrl+Enter`）。

> 仓库装了 `commit-msg` 钩子（`.githooks/commit-msg`），message 不合规会在提交时直接报错并被拦下，
> 不是 VS Code 坏了，改好 message 再提交即可。规则见 `docs/03-提交规范.md`。
> 提交只写到**本地仓库**；要上 GitHub 得先给仓库配好远端（`git remote add origin <地址>`），
> 之后 VS Code 才会出现「发布分支 / 同步」按钮。

## 3. 切分支 / 新建分支

VS Code 左下角状态栏点当前分支名（如 `main`）→ 选择「创建新分支」，命名 `feat/你的拼音-模块`。
每天开工前切回 `main` 同步，再切回自己的分支继续写。

## 4. 一键跑主机校验

- `Ctrl+Shift+B`：默认构建任务 = 先刷新 `compile_commands.json`（给 clangd 用），再 `host_check.sh`（算法 + 应用联调 + 模型），最后 `mw_check.sh`（中间件 6 组桩测试）。
- 只跑中间件：`Ctrl+Shift+P` → 输入 `Tasks: Run Test Task`（运行测试任务）→ 选「校验：中间件（mw_check）」。
- 也可以开终端手敲：

```bash
bash tools/mw_check.sh    # 中间件：124 项检查
bash tools/host_check.sh  # 算法/应用：C 严格告警 + 联调 + 模型
```

终端里如果 `bash` 报找不到，说明本机 Git Bash 没进 PATH；任选一种解决：
装 Git for Windows（勾选把 Git 加进 PATH），或者用开始菜单里的 Git Bash 打开仓库目录再跑。
校验失败时，错误行会带 `文件:行:列`，点终端里的路径能直接跳过去（需要 `g++` 在 PATH 里）。

## 5. 哪些目录别乱提交

- `Reference/cloned_tongji_sp_middleware/` 是**克隆来的同济参考代码**（详见 `Reference/README.md`），
  **不入库、只在本机保留**（已加进 `.gitignore`，提交时不会带上它）。
- `build_host/` 是校验产物，已被 `.gitignore` 忽略，不会进暂存区。
- `Core/`（CubeMX 生成物）只由一个人负责，别顺手提交自己生成的版本。

#!/usr/bin/env python3
"""检查一条 commit message 是否合规。

用法：
    python tools/check_msg.py "feat(pid): 加积分分离，超调 18%→6%"
    python tools/check_msg.py --file .git/COMMIT_EDITMSG     # 给钩子用
    echo "update" | python tools/check_msg.py                # 从 stdin 读

退出码：0 合规，1 不合规，2 用法错误。
只依赖标准库，不需要 pip install。
"""
import re
import sys

TYPES = ("feat", "fix", "refactor", "docs", "test",
         "chore", "tune", "style", "exp")

# 整条 subject 等于这些词 = 等于没写
BLACKLIST = {
    "update", "updates", "modify", "modified", "change", "changes",
    "tmp", "temp", "wip", "test", "test1", "debug", "fix", "fix bug",
    "commit", "save", "backup", "1", ".", "...",
    "修改", "改", "改了", "更新", "提交", "保存", "测试", "临时", "备份",
}

PATTERN = re.compile(
    r"^(?P<type>[a-z]+)(?:\((?P<scope>[a-z0-9_./-]+)\))?: (?P<subject>.+)$"
)
MAX_LEN = 72
MIN_SUBJECT = 4


def load_message(argv):
    if "--file" in argv:
        path = argv[argv.index("--file") + 1]
        with open(path, encoding="utf-8", errors="replace") as f:
            raw = f.read()
        # 去掉注释行（git 默认以 # 开头）和空行
        lines = [ln for ln in raw.splitlines()
                 if ln.strip() and not ln.strip().startswith("#")]
        return "\n".join(lines)
    if argv:
        return argv[0]
    return sys.stdin.read()


def check(msg):
    """返回 (ok, 原因, 建议)"""
    msg = msg.strip()
    if not msg:
        return False, "message 为空", "至少写清做了什么"

    first = msg.splitlines()[0].strip()

    # 合并提交与回滚提交放行
    if first.startswith("Merge ") or first.startswith('Revert "'):
        return True, "合并/回滚提交，跳过格式检查", ""

    m = PATTERN.match(first)
    if not m:
        return (False,
                "缺少「类型(范围): 描述」结构",
                '正确写法：feat(pid): 加积分分离，100rpm 超调从 18% 降到 6%')

    mtype = m.group("type")
    subject = m.group("subject").strip()

    if mtype not in TYPES:
        return (False,
                f"未知类型 `{mtype}`",
                "可用类型：" + " / ".join(TYPES))

    if subject.lower() in BLACKLIST or subject in BLACKLIST:
        return (False,
                f"「{subject}」是低信息量 message，等于没写",
                "写清「改了什么 + 结果如何」，例如：tune(pid): Kp 1.0→1.5，上升时间 180ms→95ms")

    if len(subject) < MIN_SUBJECT:
        return (False,
                f"描述只有 {len(subject)} 个字，太短",
                "至少说清改了哪个东西")

    if len(first) > MAX_LEN:
        return (False,
                f"首行 {len(first)} 字符，超过 {MAX_LEN}",
                "首行只写摘要，细节放正文（空一行后写）")

    if first.endswith("。"):
        return (False, "首行结尾不要写句号", "去掉末尾的「。」")

    return True, "合规", ""


def main():
    argv = sys.argv[1:]
    if argv and argv[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    try:
        msg = load_message(argv)
    except (IndexError, OSError) as e:
        print(f"用法错误：{e}", file=sys.stderr)
        return 2

    ok, reason, hint = check(msg)
    if ok:
        print(f"OK    {reason}")
        return 0

    print(f"FAIL  {reason}")
    if hint:
        print(f"      建议：{hint}")
    return 1


if __name__ == "__main__":
    sys.exit(main())

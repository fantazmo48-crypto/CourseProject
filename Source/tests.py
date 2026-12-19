"""Проверка через консольный интерфейс. Каждый запуск получает новую папку."""
import re
from pathlib import Path
from subprocess import run
from tempfile import mkdtemp

root = Path(__file__).resolve().parent
sample = (root / "input.txt").read_text(encoding="utf-8").splitlines()
base = Path(mkdtemp(prefix="test31_"))
print(base)

def check(name, lines, keys, expected, *messages, blocked=False):
    folder = base / name
    folder.mkdir()
    if lines is not None:
        (folder / "input.txt").write_text("\n".join(lines), encoding="utf-8")
    archive = folder / "archive.txt"
    if blocked:
        archive.mkdir()
    result = run([root / "service.exe"], cwd=folder, input=keys, encoding="utf-8",
                 capture_output=True, timeout=10)
    (folder / "log.txt").write_text(result.stdout, encoding="utf-8")
    assert result.returncode == int(blocked), result
    actual = archive.read_text().splitlines() if archive.is_file() else []
    assert actual == expected, (name, actual)
    if name == "menu":
        assert re.findall(r"^(\d) - ", result.stdout, re.M) == list("123456780")
    if name == "help":
        assert "9 - " not in result.stdout and result.stdout.count("8 - Справка") == 2
    if name == "archive_labels":
        assert re.findall(r"^\| (\d\d:\d\d) \|", result.stdout, re.M) == ["09:15","09:00","09:05","09:17"]
    for message in messages:
        assert message in result.stdout, (name, message, result.stdout)
    print("OK", name)

ordered = [sample[i] for i in [3,0,1,4]]
check("sample", sample, "1\n3\n4\n5\n6\n7\n0\n", ordered,
      "Принято: 5, ошибок: 1, дублей: 1, записано: 4", "09:05 |    4")
check("empty", [], "1\n3\n4\n5\n6\n7\n0\n", [], "Буфер пуст.", "Записано: 0")
check("missing", None, "1\n0\n", [], "Не удалось прочитать")
check("manual", None, "2\n23:59 99 100000 100000\n2\n00:00 1 0 0\n0\n",
      ["23:59 99 100000 100000","00:00 1 0 0"])
check("bad", ["24:00 1 1 1","10:60 1 1 1","00:00 0 0 0","10:01 1 100001 0",
              "10:01 1 20 21","10:01 1 1 1 x","a"*140+sample[0],"10:01 1 1",""],
      "1\n7\n0\n", [], "ошибок: 8")
first = "23:30 1 8 1"
last = "00:30 1 8 1"
for name,n,end,periods in [
    ("time_only",89,last,0), ("fill_only",90,"00:29 1 8 1",0),
    ("midnight",90,last,1), ("full",100,first,1), ("almost",99,first,0)]:
    check(name,[first]*(n-1)+[end],"1\n7\n0\n",[first],f"Периодов: {periods}")
check("two_periods",[first]*200,"1\n7\n0\n",[first,first],"Периодов: 2","дублей: 198")
check("blocked",sample,"1\n5\n7\n",[],"дублей: 0, записано: 0","В буфере 5 из 100",blocked=True)
check("append",sample,"1\n5\n1\n0\n",ordered*2)

check("menu", None,"0\n", [],"1 - Загрузить","8 - Справка","Выберите пункт (1–8) или 0 для выхода:", "-" * 60,"0 - Выход")
check("archive_labels", sample,"1\n5\n6\n0\n",ordered,"Время","Узел","Уведомления","Сбои","09:15 |    5")
check("invalid_command",None,"9\n10\nx\n0\n",[],"от 1 до 8 или 0")
check("help",None,"8\n0\n",[],"09:15 5 200 4","60 минут")

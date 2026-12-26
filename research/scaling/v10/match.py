from pathlib import Path
s=Path('bench10.py').read_text().replace("'/tmp/base'", "'/tmp/basep'")
exec(s)

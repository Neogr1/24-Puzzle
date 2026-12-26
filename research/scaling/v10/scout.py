from pathlib import Path
s=Path('bench10.py').read_text().replace("exe if a else '/tmp/base'", "('/tmp/race' if a in [22,23] else '/tmp/ladder') if a else '/tmp/base'")
s=s[:s.index("if __name__==")]
exec(s)
trial(7,'dev2',2.35,'scout',[0,22,23,3,7,16,35,38],None)

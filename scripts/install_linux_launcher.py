"""Install optional per-user ZomChess launcher for an existing executable."""
from pathlib import Path
import os, shutil, sys
root=Path(__file__).resolve().parents[1]
exe=Path(sys.argv[1] if len(sys.argv)>1 else root/'build/ZomChess').resolve(strict=True)
base=Path(os.environ.get('XDG_DATA_HOME',Path.home()/'.local/share'))
icon=base/'icons/hicolor/256x256/apps/zomchess.png'
icon.parent.mkdir(parents=True,exist_ok=True)
shutil.copy2(root/'assets/icons/zomchess.png',icon)
desktop=base/'applications/io.github.luanium.zomchess.desktop'
desktop.parent.mkdir(parents=True,exist_ok=True)
escaped=str(exe).replace('\\','\\\\').replace('"','\\"').replace('%','%%').replace('$','\\$').replace('`','\\`')
desktop.write_text('[Desktop Entry]\nType=Application\nName=ZomChess\nExec="'+escaped+'"\nIcon=zomchess\nTerminal=false\nCategories=Game;StrategyGame;\nStartupWMClass=ZomChess\n')
print(desktop)

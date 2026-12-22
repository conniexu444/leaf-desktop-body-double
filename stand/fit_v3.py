"""Regenerate the explicitly named copies of the confirmed v3 ring and stand."""
import argparse
from stand import Stand, FitCheck, OUT, POCKET
from fit import verify

def export(item,kind):
    item.name=f"Leaf-v3-{kind}-{POCKET:.1f}"
    item.folder=OUT/"v3"
    item.folder.mkdir(exist_ok=True)
    item.export()
    verify(item)

if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--stand",action="store_true",help="Also build the matching straight-cable stand")
    args=cli.parse_args()
    export(FitCheck(),"test")
    if args.stand:
        export(Stand(),"straight")

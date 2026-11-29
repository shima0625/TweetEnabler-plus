"""Compatibility entry point for the standard Theos make package target."""
import argparse,pathlib,subprocess,sys
parser=argparse.ArgumentParser()
parser.add_argument('--output-dir',type=pathlib.Path,default=pathlib.Path('packages'))
args=parser.parse_args()
base=pathlib.Path(__file__).resolve().parent.parent
subprocess.run(['make','package','PYTHON='+sys.executable,'THEOS_PACKAGE_DIR='+str(args.output_dir.resolve())],cwd=base,check=True)

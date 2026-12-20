from pathlib import Path
import shutil
# Only generated build products are removed. Inputs, outputs and evidence survive.
root = Path(__file__).resolve().parents[1]
shutil.rmtree(root / 'build', ignore_errors=True)

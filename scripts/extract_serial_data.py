from pathlib import Path
import argparse
import csv
import re

ROOT = Path(__file__).resolve().parents[1]

# 從韌體讀取欄位定義，支援原始紀錄沒有表頭的情況。
def extract(source, mode, output):
    firmware = (ROOT / 'firmware' / mode / 'sketch.ino').read_text(encoding='utf-8')
    fields = re.search(r'"CSV_HEADER,([^"]+)"', firmware).group(1).split(',')
    extra = ['fault_case', 'mpu_attempts', 'mpu_read_errors', 'injected_delay_ms']
    rows, diag = {}, {}
    for line in source.read_text(encoding='utf-8-sig').splitlines():
        line = line.strip()
        if line.startswith('CSV_HEADER,'):
            if next(csv.reader([line]))[1:] != fields:
                raise ValueError('Unexpected CSV header')
        elif line.startswith(('CSV,', 'DIAG,')):
            tag, *row = next(csv.reader([line]))
            target = rows if tag == 'CSV' else diag
            if len(row) != (len(fields) if tag == 'CSV' else 6):
                raise ValueError('Unexpected column count: ' + line)
            w = int(row[0])
            if w in target:
                raise ValueError('Duplicate window; supply one run only')
            target[w] = row
    if not rows or sorted(rows) != list(range(1, len(rows)+1)):
        raise ValueError('Incomplete window sequence')
    if mode == 'fault_injection' and rows.keys() != diag.keys():
        raise ValueError('CSV/DIAG windows do not match')
    if mode == 'monitoring' and diag:
        raise ValueError('Choose matching firmware mode')
    # 保留原始小數、nan 及狀態；依視窗合併診斷欄位。
    result = []
    for w,row in sorted(rows.items()):
        if mode == 'fault_injection':
            d = diag[w]
            if row[fields.index('dht_valid')] != d[4] or int(row[fields.index('samples')]) != int(d[2])-int(d[3]):
                raise ValueError('Diagnostic mismatch')
            row = row + [d[1],d[2],d[3],d[5]]
        result.append(row)
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open('w',encoding='utf-8-sig',newline='') as f:
        writer=csv.writer(f);writer.writerow(fields+(extra if mode=='fault_injection' else []));writer.writerows(result)
    print(f'Saved {len(rows)} records: {output}')

if __name__ == '__main__':
    p=argparse.ArgumentParser(description='Extract one Wokwi run')
    p.add_argument('--mode',choices=['monitoring','fault_injection'])
    p.add_argument('--source',type=Path);p.add_argument('--output',type=Path)
    a=p.parse_args()
    if a.source or a.output:
        if not(a.mode and a.source and a.output):p.error('--mode, --source, --output must be supplied together')
        extract(a.source,a.mode,a.output)
    else:
        for mode in ([a.mode] if a.mode else ['monitoring','fault_injection']):
            extract(ROOT/'data/raw'/f'{mode}_serial_log.txt',mode,ROOT/'data/processed'/f'{mode}_data.csv')

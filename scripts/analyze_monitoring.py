from pathlib import Path
import pandas as pd
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

# 1. 讀取與檢查資料（以專案根目錄定位）
BASE = Path(__file__).resolve().parents[1]
CSV = BASE / 'data/processed/monitoring_data.csv'
OUT = BASE / 'results/monitoring'
OUT.mkdir(parents=True,exist_ok=True)
df = pd.read_csv(CSV).sort_values('window').reset_index(drop=True)
required = {'window', 'uptime_ms', 'synthetic_rms_g', 'test_amplitude_g',
            'instant_vibration', 'confirmed_vibration', 'effective_rate_hz',
            'avg_interval_ms', 'min_interval_ms', 'max_interval_ms',
            'estimated_frequency_hz', 'vibration_valid', 'just_confirmed',
            'final_led_status', 'dht_valid'}
if not required.issubset(df.columns):
    raise ValueError(f'Missing columns: {required - set(df.columns)}')
if df.empty or df['window'].duplicated().any():
    raise ValueError('Empty data or duplicate windows')
if not df['window'].diff().dropna().eq(1).all():
    raise ValueError('Missing test windows')
# 保留缺失值；無效振動資料不視為正常或 0
valid = df['vibration_valid'].eq(1) & df['synthetic_rms_g'].notna()
rms = df['synthetic_rms_g'].where(valid)
x = df['window']
WARNING, ALARM = 0.25, 0.40
# 兩條警報門檻為專案自行設定的模擬測試值
plt.rcParams.update({'figure.dpi': 120, 'font.size': 11})

# 共用圖表格式

def finish(fig, ax, name):
    ax.set_xlabel('Test window')
    ax.set_xticks(x if len(x) <= 30 else x.iloc[::max(1,len(x)//15)])
    ax.grid(alpha=0.23)
    ax.legend(loc='best')
    fig.tight_layout()
    fig.savefig(OUT / name, dpi=240, bbox_inches='tight')
    plt.close(fig)

# 2. RMS 趨勢與警報門檻
fig, ax = plt.subplots(figsize=(10, 4.6))
ax.plot(x, rms, '-', color='#365d84', label='Synthetic RMS')
for mask, color in [(rms.lt(WARNING),'#15803d'),(rms.ge(WARNING)&rms.lt(ALARM),'#b7791f'),(rms.ge(ALARM),'#b91c1c')]:
    ax.scatter(x[mask], rms[mask], color=color, zorder=3)
ax.axhline(WARNING, color='#b7791f', linestyle='--', label='Warning threshold (0.25 g)')
ax.axhline(ALARM, color='#b91c1c', linestyle='--', label='Alarm threshold (0.40 g)')
ax.set(ylabel='RMS (g)', title='Synthetic vibration RMS and alarm thresholds', ylim=(0, max(0.5, float(rms.max())*1.1) if valid.any() else 0.5))
finish(fig, ax, 'rms_trend.png')

# 3. 即時狀態與確認狀態比較；無效資料留空
levels = {'NORMAL':0, 'WARNING':1, 'ALARM':2}
instant = df['instant_vibration'].map(levels).where(valid)
confirmed = df['confirmed_vibration'].map(levels).where(valid)
fig, ax = plt.subplots(figsize=(10, 4.6))
ax.step(x, instant, where='post', linestyle='--', marker='o', label='Instant vibration')
ax.step(x, confirmed, where='post', marker='s', label='Confirmed vibration')
ax.set_yticks([0,1,2], ['NORMAL','WARNING','ALARM'])
ax.set_ylim(-0.25, 2.25)
ax.set_title('Alarm persistence: instant vs confirmed status')
finish(fig, ax, 'alarm_persistence.png')

# 4. 有效取樣頻率與 100 Hz 目標比較
fig, ax = plt.subplots(figsize=(10, 4.6))
ax.plot(x, df['effective_rate_hz'], 'o-', label='Effective sampling rate')
ax.axhline(100, linestyle='--', label='Target (100 Hz)')
ax.set(ylabel='Sampling rate (Hz)', title='Effective sampling rate by window')
finish(fig, ax, 'sampling_rate.png')

# 5. 每個視窗的最小、平均與最大取樣間隔
fig, ax = plt.subplots(figsize=(10, 4.6))
for field, label in [('min_interval_ms','Minimum'), ('avg_interval_ms','Average'), ('max_interval_ms','Maximum')]:
    ax.plot(x, df[field], 'o-', label=label)
ax.axhline(10, linestyle='--', label='Target (10 ms)')
ax.set(ylabel='Sampling interval (ms)', title='Sampling interval variation')
finish(fig, ax, 'sampling_intervals.png')

# 6. 異常事件與確認狀態轉換表（依實際資料，不補造紀錄）
events = []
for i, row in df.iterrows():
    if not valid.iloc[i]:
        continue
    previous_valid = i > 0 and valid.iloc[i-1]
    prev_instant = df.loc[i-1, 'instant_vibration'] if previous_valid else None
    prev_confirmed = df.loc[i-1, 'confirmed_vibration'] if previous_valid else None
    current_i = row['instant_vibration']
    current_c = row['confirmed_vibration']
    def add(event):
        events.append({'window': row['window'], 'uptime_ms': row['uptime_ms'],
                       'event': event, 'rms_g': row['synthetic_rms_g'],
                       'instant': current_i, 'confirmed': current_c,
                       'final_led': row['final_led_status']})
    if current_i in ('WARNING','ALARM') and current_i != prev_instant:
        add('THRESHOLD_EXCEEDED_' + current_i)
    if row['just_confirmed'] == 1:
        add('CONFIRMED_' + current_c)
    if previous_valid and current_i == 'NORMAL' and prev_instant in ('WARNING','ALARM'):
        if prev_confirmed == 'NORMAL' and current_c == 'NORMAL':
            add('UNCONFIRMED_EXCURSION_ENDED')
        elif prev_confirmed in ('WARNING','ALARM') and current_c == 'NORMAL':
            add('CONFIRMED_' + prev_confirmed + '_CLEARED')
columns = ['window','uptime_ms','event','rms_g','instant','confirmed','final_led']
pd.DataFrame(events, columns=columns).to_csv(OUT / 'alarm_events.csv', index=False, encoding='utf-8-sig')

# 7. 輸出分析摘要
rate = df['effective_rate_hz']
freq = df['estimated_frequency_hz'].where(valid)
max_gap = df['max_interval_ms']
if max_gap.notna().any():
    worst = df.loc[max_gap.idxmax()]
    worst_text = f"{worst['max_interval_ms']:.2f} ms (Window {int(worst['window'])})"
else:
    worst_text = 'NO DATA'
lines = [
    f'Windows: {len(df)}',
    f'Time span: {(df.uptime_ms.iloc[-1]-df.uptime_ms.iloc[0])/1000:.3f} s between first and last records',
    f'Invalid DHT windows: {int(df.dht_valid.ne(1).sum())}',
    f'Mean sampling rate: {rate.mean():.2f} Hz',
    f'Sampling rate range: {rate.min():.2f} - {rate.max():.2f} Hz',
    f'Mean window-average interval: {df.avg_interval_ms.mean():.3f} ms',
    f'Largest recorded interval: {worst_text}',
    f'Estimated vibration frequency range: {freq.min():.2f} - {freq.max():.2f} Hz',
    f'Instant non-normal windows: {int((valid & df.instant_vibration.isin(["WARNING","ALARM"])).sum())}',
    f'Confirmed non-normal windows: {int((valid & df.confirmed_vibration.isin(["WARNING","ALARM"])).sum())}',
    f'Confirmed event windows: {df.loc[valid & df.just_confirmed.eq(1), "window"].tolist()}',
    'RMS and vibration frequency describe the synthetic test signal, not measured mechanical vibration.',
    'Thresholds and persistence rules are demonstration settings, not industrial safety standards.',
]
summary = '\n'.join(lines)
(OUT / 'summary.txt').write_text(summary+'\n', encoding='utf-8')
print(summary)
print(f'\nAnalysis completed. Results saved to: {OUT}')

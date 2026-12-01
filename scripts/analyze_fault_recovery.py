"""以實際 Wokwi 故障測試紀錄分析診斷與恢復。"""
from pathlib import Path
import pandas as pd
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

# 路徑以程式所在位置為基準，不受終端機目前路徑影響
BASE = Path(__file__).resolve().parents[1]
SOURCE = BASE / 'data/processed/fault_injection_data.csv'
OUT = BASE / 'results/fault_recovery'
OUT.mkdir(parents=True,exist_ok=True)
df = pd.read_csv(SOURCE, encoding='utf-8-sig').sort_values('window')
# 確認單次測試紀錄完整，避免將不同實驗串成一條時間線
if df.window.tolist() != list(range(1, 38)):
    raise ValueError('Expected complete unique windows 1-37')
if not (df.uptime_ms.diff().dropna() == 1000).all():
    raise ValueError('Unexpected reporting interval')
if not (df.samples == df.mpu_attempts - df.mpu_read_errors).all():
    raise ValueError('Inconsistent read counts')

# 分段依照實際 故障注入時程，不使用估計或補值
phases = [(1,5,'Baseline','BASELINE_RECOVERY'),(6,9,'I2C failure','I2C_FAILURE'),
          (10,13,'I2C recovery','BASELINE_RECOVERY'),(14,19,'DHT failure','DHT_FAILURE'),
          (20,24,'Before blocking','BASELINE_RECOVERY'),(25,29,'Blocking delay','BLOCKING_DELAY'),
          (30,34,'After blocking','BASELINE_RECOVERY'),(35,37,'Extended recovery','BASELINE_RECOVERY')]
for start,end,name,case in phases:
    if not df.loc[df.window.between(start,end),'fault_case'].eq(case).all():
        raise ValueError(f'Unexpected fault case: {name}')

# 缺失資料維持 NaN；零成功取樣則保留真實的 0 Hz
w = df.window
valid = df.mpu_window_valid.eq(1)
rms = df.synthetic_rms_g.where(df.vibration_valid.eq(1))
plt.rcParams.update({'font.size':10,'axes.spines.top':False,'axes.spines.right':False})

# 所有趨勢圖共用故障區間及座標設定
faults = [(6,9,'I2C failure'),(14,19,'DHT failure'),(25,29,'80 ms blocking')]
def plot_base(title,ylabel):
    fig,ax=plt.subplots(figsize=(12,4.6))
    for (a,b,label),color in zip(faults,['#b91c1c','#d97706','#64748b']):
        ax.axvspan(a-.5,b+.5,alpha=.12,color=color,label=label)
    ax.set(title=title,xlabel='Test window',ylabel=ylabel,xlim=(.5,37.5))
    ax.set_xticks([1,5,6,9,10,14,19,20,24,25,29,30,34,37])
    ax.grid(axis='y',alpha=.25)
    return fig,ax

def save(fig,ax,name):
    ax.legend(loc='upper center',bbox_to_anchor=(.5,-.19),ncol=3,fontsize=9,frameon=False)
    fig.tight_layout(); fig.savefig(OUT/name,dpi=240,bbox_inches='tight'); plt.close(fig)

# 01：比較讀取嘗試、成功與失敗次數
fig,ax=plot_base('I2C read failure and recovery','Reads per window')
ax.bar(w,df.samples,label='Successful reads',width=.72,color='#15803d')
ax.bar(w,df.mpu_read_errors,bottom=df.samples,label='Failed reads',width=.72,color='#b91c1c')
ax.set_ylim(0,110); save(fig,ax,'i2c_reads.png')

# 02：感測器有效性與最終狀態，分軌表示以免曲線重疊
fig,ax=plot_base('Sensor validity and final status','Diagnostic signal')
for offset,values,label in [(4,df.mpu_window_valid,'MPU valid'),(2,df.dht_valid,'DHT valid'),(0,df.final_led_status.eq('NORMAL').astype(int),'Final status NORMAL')]:
    ax.step(w,offset+values,where='post',label=label,linewidth=2)
    ax.scatter(w,offset+values,s=12)
ax.set_yticks([0,1,2,3,4,5],['Not NORMAL','NORMAL','DHT invalid','DHT valid','MPU invalid','MPU valid'])
ax.set_ylim(-.4,5.4); save(fig,ax,'sensor_validity.png')

# 03：全程有效取樣頻率；I2C 失敗時確實沒有成功取樣
fig,ax=plot_base('Effective sampling rate: fault and recovery','Sampling rate (Hz)')
ax.plot(w,df.effective_rate_hz,'o-',label='Effective rate',markersize=4)
ax.axhline(100,linestyle='--',label='Target 100 Hz'); ax.set_ylim(-5,108)
save(fig,ax,'sampling_rate.png')

# 04：缺失間隔不補零、不連接斷點
fig,ax=plot_base('Sampling interval variation','Interval (ms)')
for col,label in [('min_interval_ms','Minimum'),('avg_interval_ms','Average'),('max_interval_ms','Maximum')]:
    ax.plot(w,df[col].where(valid),'o-',label=label,markersize=3)
ax.axhline(10,linestyle='--',label='Target 10 ms'); save(fig,ax,'sampling_intervals.png')

# 05：確認合成振動 RMS 在通訊中斷時為缺失而非零
fig,ax=plot_base('Synthetic vibration RMS and missing data','Synthetic RMS (g)')
ax.plot(w,rms,'o-',label='Synthetic RMS',markersize=4)
ax.axhline(.25,color='#b7791f',linestyle='--',label='Warning threshold')
ax.axhline(.40,color='#b91c1c',linestyle=':',label='Alarm threshold'); ax.set_ylim(0,.46)
save(fig,ax,'rms_validity.png')

# 06：逐階段統計，將故障後額外三個視窗獨立保留
rows=[]
for a,b,name,case in phases:
    s=df[df.window.between(a,b)]
    attempts=int(s.mpu_attempts.sum()); errors=int(s.mpu_read_errors.sum())
    rows.append(dict(phase=name,first_window=a,last_window=b,windows=len(s),mpu_attempts=attempts,
        mpu_errors=errors,mpu_successes=int(s.samples.sum()),mpu_error_pct=100*errors/attempts if attempts else float('nan'),
        invalid_dht_windows=int(s.dht_valid.eq(0).sum()),no_data_windows=int(s.final_led_status.eq('NO DATA').sum()),
        mean_rate_hz=s.effective_rate_hz.mean(),mean_avg_interval_ms=s.avg_interval_ms.mean(),
        mean_max_interval_ms=s.max_interval_ms.mean(),largest_interval_ms=s.max_interval_ms.max()))
summary=pd.DataFrame(rows)
summary.to_csv(OUT/'phase_statistics.csv',index=False,encoding='utf-8-sig',float_format='%.4f',na_rep='nan')
comparison=summary.set_index('phase').loc[['Before blocking','Blocking delay','After blocking']]
fig,ax=plt.subplots(figsize=(8,4.6))
bars=ax.bar(['Before\nW20-24','During\nW25-29','After\nW30-34'],comparison.mean_rate_hz,color=['#15803d','#b7791f','#15803d'])
ax.bar_label(bars,fmt='%.1f Hz',padding=4); ax.axhline(100,linestyle='--',label='Target 100 Hz')
ax.set(title='Controlled blocking experiment: mean effective rate',ylabel='Mean rate (Hz)',ylim=(0,112))
ax.legend(frameon=False); ax.grid(axis='y',alpha=.2); fig.tight_layout()
fig.savefig(OUT/'blocking_comparison.png',dpi=240); plt.close(fig)

# 08：由實際狀態欄位擷取故障開始與排除時點
changes=df.fault_case.ne(df.fault_case.shift()); events=df.loc[changes,['window','uptime_ms','fault_case','mpu_read_errors','dht_valid','injected_delay_ms','effective_rate_hz','final_led_status']].copy()
events=events[events.window.ne(1)]
events.insert(2,'previous_case',df.fault_case.shift().loc[events.index])
events.to_csv(OUT/'fault_transitions.csv',index=False,encoding='utf-8-sig')

# 09：可讀的實驗結果摘要，避免把注入故障當成自然故障
before,during,after=comparison.mean_rate_hz.tolist()
loss=100*(before-during)/before
s1=summary.set_index('phase').loc['I2C failure']; s2=summary.set_index('phase').loc['I2C recovery']; s3=summary.set_index('phase').loc['DHT failure']
text=f'''Windows: {len(df)} (planned 1-34; extra recovery 35-37)
Time span: {(df.uptime_ms.iloc[-1]-df.uptime_ms.iloc[0])/1000:.3f} s between first and last reports
I2C failure: {int(s1.mpu_errors)}/{int(s1.mpu_attempts)} failed reads; recovery: {int(s2.mpu_successes)}/{int(s2.mpu_attempts)} successful reads
DHT failure: {int(s3.invalid_dht_windows)} invalid windows; {int(s3.mpu_successes)}/{int(s3.mpu_attempts)} successful MPU reads; valid again at W20
Blocking mean rate: {before:.1f} -> {during:.1f} -> {after:.1f} Hz
Relative rate decrease: {loss:.2f}%
Mean window-average intervals: {' / '.join(f'{v:.3f}' for v in comparison.mean_avg_interval_ms)} ms
Mean per-window maximum intervals: {' / '.join(f'{v:.3f}' for v in comparison.mean_max_interval_ms)} ms
Largest recorded interval: {df.max_interval_ms.max():.2f} ms (W{int(df.loc[df.max_interval_ms.idxmax(),'window'])})
NO DATA windows: {int(df.final_led_status.eq('NO DATA').sum())} (includes startup W1)
Fault transitions: {len(events)}
Limits: synthetic RMS; simulated intentional faults; no physical equipment or industrial safety validation.
The blocking experiment does not identify the root cause of pre-existing sampling jitter.
'''
(OUT/'summary.txt').write_text(text,encoding='utf-8')
print(text); print('Analysis completed:',OUT)

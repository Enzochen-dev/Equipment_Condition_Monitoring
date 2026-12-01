"""驗證封存實驗資料與可重現分析結果，不適用於不同時程的測試。"""
from pathlib import Path
import pandas as pd
import math

ROOT = Path(__file__).resolve().parents[1]
m = pd.read_csv(ROOT/'data/processed/monitoring_data.csv')
f = pd.read_csv(ROOT/'data/processed/fault_injection_data.csv')
assert m.shape == (23,24) and f.shape == (37,28)
for data,n in [(m,23),(f,37)]:
    assert data.window.tolist() == list(range(1,n+1))
    assert data.uptime_ms.diff().dropna().eq(1000).all()
assert m.loc[m.just_confirmed.eq(1),'window'].tolist() == [11,18]
assert m.instant_vibration.isin(['WARNING','ALARM']).sum() == 10
assert m.confirmed_vibration.isin(['WARNING','ALARM']).sum() == 4
assert m.loc[m.window.between(4,5),'confirmed_vibration'].eq('NORMAL').all()
assert round(m.effective_rate_hz.mean(),2) == 95.65
assert len(pd.read_csv(ROOT/'results/monitoring/alarm_events.csv')) == 8
# 依照故障時程驗證資料有效性、錯誤次數與恢復狀態。
assert f.samples.eq(f.mpu_attempts-f.mpu_read_errors).all()
i=f[f.window.between(6,9)]; r=f[f.window.between(10,13)]
assert i.mpu_attempts.sum() == i.mpu_read_errors.sum() == 381
assert i.samples.eq(0).all() and i.synthetic_rms_g.isna().all() and i.mpu_window_valid.eq(0).all()
assert r.samples.sum()==376 and r.mpu_read_errors.eq(0).all() and r.mpu_window_valid.eq(1).all()
d=f[f.window.between(14,19)]
assert d.dht_valid.eq(0).all() and d.samples.sum()==562 and d.mpu_read_errors.eq(0).all()
assert d.temperature_c.isna().all() and d.humidity_pct.isna().all()
assert f.loc[f.window.eq(20),'dht_valid'].item()==1
assert f.final_led_status.eq('NO DATA').sum()==11
rates=[f.loc[f.window.between(a,b),'effective_rate_hz'].mean() for a,b in [(20,24),(25,29),(30,34)]]
assert all(math.isclose(x,y) for x,y in zip(rates,[93.6,85.8,93.6]))
assert f.loc[f.window.between(25,29),'injected_delay_ms'].eq(80).all()
assert f.loc[f.window.between(25,29),'mpu_read_errors'].eq(0).all()
assert len(pd.read_csv(ROOT/'results/fault_recovery/fault_transitions.csv'))==6
assert len(list((ROOT/'results/monitoring').glob('*.png')))==4
assert len(list((ROOT/'results/fault_recovery').glob('*.png')))==6
print('PASS: archived schemas, windows, persistence, I2C/DHT failures and recovery, blocking statistics, event counts and plot inventory.')

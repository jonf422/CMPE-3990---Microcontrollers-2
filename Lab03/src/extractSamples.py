"""
Extract ADC samples stored in the Trinket M0's flash, save them, and plot them.

1. Double-tap reset so the TRINKETBOOT drive appears.
2. Copy CURRENT.UF2 from that drive into this folder.
3. Run:  python extract_samples.py CURRENT.UF2

Requires: pip install numpy matplotlib
"""
import struct
import sys

import matplotlib.pyplot as plt
import numpy as np

UF2_MAGIC0  = 0x0A324655
DATA_ADDR   = 0x00030000
NUM_SAMPLES = 2000
VREF_MV     = 3300
MAX_COUNT   = 4095      # 12-bit

# Time between samples in microseconds. None = plot against sample number.
SAMPLE_PERIOD_US = None

# ---------- Read samples out of CURRENT.UF2 ----------
path = sys.argv[1] if len(sys.argv) > 1 else "CURRENT.UF2"
with open(path, "rb") as f:
    uf2 = f.read()

# Each UF2 block is 512 bytes: header (target address, payload size), data at offset 32.
flash = {}
for i in range(0, len(uf2), 512):
    block = uf2[i:i + 512]
    magic0, _magic1, _flags, addr, size = struct.unpack("<5I", block[:20])
    if magic0 != UF2_MAGIC0:
        continue
    for j in range(size):
        flash[addr + j] = block[32 + j]

try:
    raw_bytes = bytes(flash[DATA_ADDR + k] for k in range(NUM_SAMPLES * 2))
except KeyError:
    sys.exit(f"CURRENT.UF2 does not cover 0x{DATA_ADDR:X}; check the file.")

raw = np.array(struct.unpack(f"<{NUM_SAMPLES}H", raw_bytes))

if np.all(raw == 0xFFFF):
    sys.exit("All samples are 0xFFFF: the flash area is erased but was never written.")

mv = raw * VREF_MV / MAX_COUNT

if SAMPLE_PERIOD_US is None:
    t = np.arange(NUM_SAMPLES)
    t_label = "Sample"
else:
    t = np.arange(NUM_SAMPLES) * SAMPLE_PERIOD_US
    t_label = "Time (us)"

# ---------- Save CSV ----------
with open("samples.csv", "w") as f:
    f.write("index,raw,mv\n")
    for i in range(NUM_SAMPLES):
        f.write(f"{i},{raw[i]},{mv[i]:.2f}\n")
print(f"Wrote {NUM_SAMPLES} samples to samples.csv")

# ---------- Statistics ----------
mean = np.mean(mv)
std = np.std(mv)
print(f"Mean: {mean:.2f} mV   Std dev: {std:.2f} mV   "
      f"Min: {mv.min():.2f} mV   Max: {mv.max():.2f} mV")

# ---------- Noise plot ----------
plt.figure()
plt.plot(t, mv)
plt.axhline(y=mean, color='r', linestyle='--', label=f'Mean: {mean:.2f}')
plt.title('ADC Noise Plot')
plt.xlabel(t_label)
plt.ylabel('Voltage (mV)')
plt.legend()
plt.savefig('adc_noise_plot1.png')

# ---------- Histogram ----------
plt.figure()
plt.hist(mv, bins=20, edgecolor='black')
plt.axvline(x=mean, color='r', linestyle='--', label=f'Mean: {mean:.2f}')
plt.axvline(x=mean + std, color='g', linestyle='--', label=f'Mean + 1 Std: {mean + std:.2f}')
plt.axvline(x=mean - std, color='g', linestyle='--', label=f'Mean - 1 Std: {mean - std:.2f}')
plt.title('ADC Noise Histogram')
plt.xlabel('Voltage (mV)')
plt.ylabel('Frequency')
plt.legend()
plt.savefig('adc_noise_histogram1.png')

plt.show()
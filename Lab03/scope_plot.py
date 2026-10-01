import matplotlib.pyplot as plt
import numpy as np
import sys

# usage: python scope_plot.py [scope_0.csv]
filename = sys.argv[1] if len(sys.argv) > 1 else 'scope_0.csv'

# first two rows are headers (channel names, units)
data = np.genfromtxt(filename, delimiter=',', skip_header=2)
t = data[:, 0] * 1e3  # s -> ms
channels = data[:, 1:]

for i in range(channels.shape[1]):
    plt.plot(t, channels[:, i], label=f'CH{i + 1}')

plt.title('Oscilloscope Capture')
plt.xlabel('Time (ms)')
plt.ylabel('Voltage (V)')
plt.grid(True, alpha=0.3)
plt.legend()
plt.savefig(filename.replace('.csv', '_plot.png'))
plt.show()

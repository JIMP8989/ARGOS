import type { Flow, Telemetry } from './types'

export const demoTelemetry: Telemetry = { packetsPerSecond: 18420, throughputMbps: 742.8, activeFlows: 1284, droppedPackets: 0, capturedBytes: 8_421_883_102, capturedPackets: 12_842_102 }
export const trafficSeries = Array.from({ length: 30 }, (_, i) => ({
  time: new Date(Date.now() - (29 - i) * 60_000).toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' }),
  inbound: Math.round(520 + Math.sin(i / 3) * 110 + Math.cos(i / 5) * 65 + (i % 7) * 13),
  outbound: Math.round(210 + Math.cos(i / 4) * 55 + (i % 5) * 9)
}))
export const protocolShare = [{ name: 'TCP', value: 68, color: '#37d6e8' }, { name: 'UDP', value: 24, color: '#818cf8' }, { name: 'Other', value: 8, color: '#64748b' }]
export const demoFlows: Flow[] = [
  { id: 'fl_01J9A2', source: '192.168.1.24', sourcePort: 53142, destination: '142.250.72.14', destinationPort: 443, protocol: 'TLS', state: 'ESTABLISHED', bytes: 2_481_920, packets: 1842, age: '00:04:32' },
  { id: 'fl_01J9A3', source: '192.168.1.18', sourcePort: 54410, destination: '1.1.1.1', destinationPort: 53, protocol: 'DNS', state: 'ESTABLISHED', bytes: 1240, packets: 8, age: '00:00:12' },
  { id: 'fl_01J9A4', source: '10.0.0.12', sourcePort: 49822, destination: '104.18.32.47', destinationPort: 443, protocol: 'TLS', state: 'ESTABLISHED', bytes: 845_112, packets: 621, age: '00:02:18' },
  { id: 'fl_01J9A5', source: '192.168.1.31', sourcePort: 60120, destination: '192.168.1.1', destinationPort: 80, protocol: 'HTTP', state: 'TIME_WAIT', bytes: 18_420, packets: 32, age: '00:00:04' },
  { id: 'fl_01J9A6', source: '10.0.0.8', sourcePort: 44321, destination: '8.8.8.8', destinationPort: 53, protocol: 'DNS', state: 'ESTABLISHED', bytes: 980, packets: 6, age: '00:00:08' },
  { id: 'fl_01J9A7', source: '192.168.1.44', sourcePort: 51002, destination: '151.101.1.69', destinationPort: 443, protocol: 'TLS', state: 'ESTABLISHED', bytes: 5_218_440, packets: 3921, age: '00:08:41' },
  { id: 'fl_01J9A8', source: '10.0.0.5', sourcePort: 49801, destination: '10.0.0.21', destinationPort: 8080, protocol: 'TCP', state: 'SYN_SENT', bytes: 120, packets: 2, age: '00:00:01' }
]
export const demoEvents = [
  { time: '14:32:08.421', type: 'TLS', title: 'ClientHello observed', detail: '142.250.72.14 · SNI: www.google.com', tone: 'cyan' },
  { time: '14:32:08.109', type: 'DNS', title: 'Query resolved', detail: 'api.github.com · A · 140.82.112.5', tone: 'violet' },
  { time: '14:32:07.882', type: 'HTTP', title: 'Request headers parsed', detail: 'GET /health · 192.168.1.31 → 192.168.1.1', tone: 'blue' },
  { time: '14:32:07.314', type: 'TCP', title: 'Flow established', detail: '192.168.1.44:51002 → 151.101.1.69:443', tone: 'slate' }
]

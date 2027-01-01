export type Section = 'overview' | 'flows' | 'http' | 'tls' | 'dns' | 'settings'
export type Flow = { id: string; source: string; sourcePort: number; destination: string; destinationPort: number; protocol: string; state: string; bytes: number; packets: number; age: string }
export type Telemetry = { packetsPerSecond: number; throughputMbps: number; activeFlows: number; droppedPackets: number; capturedBytes: number; capturedPackets: number }

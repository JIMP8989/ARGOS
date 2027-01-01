import { useEffect, useMemo, useRef, useState } from 'react'
import { useVirtualizer } from '@tanstack/react-virtual'
import { Command } from 'cmdk'
import { AnimatePresence, motion } from 'framer-motion'
import { toast } from 'sonner'
import { Activity, ArrowUpRight, Cable, ChevronDown, CircleHelp, Download, ExternalLink, Gauge, Globe2, Layers3, LayoutDashboard, LockKeyhole, Menu, MoreHorizontal, Network, Radio, Search, Settings2, ShieldCheck, Sparkles, Wifi, X, Zap } from 'lucide-react'
import { Area, AreaChart, CartesianGrid, Cell, Pie, PieChart, ResponsiveContainer, Tooltip, XAxis, YAxis } from 'recharts'
import { demoEvents, demoFlows, demoTelemetry, protocolShare, trafficSeries } from './lib/mock'
import { checkApi } from './lib/api'
import type { Flow, Section } from './lib/types'

const nav = [
  { id: 'overview', label: 'Overview', icon: LayoutDashboard, group: 'MONITOR' },
  { id: 'flows', label: 'Network flows', icon: Network, count: '1.2k', group: 'MONITOR' },
  { id: 'http', label: 'HTTP', icon: Globe2, group: 'PROTOCOLS' },
  { id: 'tls', label: 'TLS', icon: LockKeyhole, group: 'PROTOCOLS' },
  { id: 'dns', label: 'DNS', icon: Cable, group: 'PROTOCOLS' },
  { id: 'settings', label: 'Settings', icon: Settings2, group: 'SYSTEM' }
] as const
const fmt = (n: number) => new Intl.NumberFormat('en-US').format(n)
const bytes = (n: number) => n > 1e9 ? `${(n / 1e9).toFixed(2)} GB` : n > 1e6 ? `${(n / 1e6).toFixed(1)} MB` : n > 1e3 ? `${(n / 1e3).toFixed(1)} KB` : `${n} B`

function App() {
  const [section, setSection] = useState<Section>('overview')
  const [query, setQuery] = useState('')
  const [mobileNav, setMobileNav] = useState(false)
  const [searchOpen, setSearchOpen] = useState(false)
  const [selected, setSelected] = useState<Flow | null>(null)
  const [apiState, setApiState] = useState<'unknown' | 'online' | 'offline'>('unknown')
  const [timeRange, setTimeRange] = useState('30m')
  const [protocolFilter, setProtocolFilter] = useState('All protocols')
  const [streamPaused, setStreamPaused] = useState(false)
  const [activeFlowIndex, setActiveFlowIndex] = useState(0)
  const filteredFlows = useMemo(() => demoFlows.filter(f => [f.source, f.destination, f.protocol, f.id].join(' ').toLowerCase().includes(query.toLowerCase()) && (protocolFilter === 'All protocols' || f.protocol === protocolFilter)), [query, protocolFilter])
  const activeNav = nav.find(n => n.id === section)
  const verifyApi = async () => { const result = await checkApi(); setApiState(result.ok ? 'online' : 'offline') }
  useEffect(() => {
    const onKey = (event: KeyboardEvent) => {
      const target = event.target as HTMLElement | null
      const typing = !!target && (target.isContentEditable || ['INPUT','TEXTAREA','SELECT'].includes(target.tagName))
      if ((event.metaKey || event.ctrlKey) && event.key.toLowerCase() === 'k') { event.preventDefault(); setSearchOpen(true); return }
      if (event.key === 'Escape') { setSearchOpen(false); setSelected(null); return }
      if (typing || event.metaKey || event.ctrlKey || event.altKey) return
      if (event.key.toLowerCase() === 'g') { (window as Window & { __argosGoPending?: boolean }).__argosGoPending = true; window.setTimeout(() => { (window as Window & { __argosGoPending?: boolean }).__argosGoPending = false }, 900); return }
      const pending = window as Window & { __argosGoPending?: boolean }
      if (pending.__argosGoPending) {
        pending.__argosGoPending = false
        const routes: Record<string, Section> = { d: 'overview', f: 'flows', h: 'http', t: 'tls', n: 'dns', s: 'settings' }
        const next = routes[event.key.toLowerCase()]
        if (next) { setSection(next); setSelected(null) }
      }
      if (section === 'flows' && (event.key.toLowerCase() === 'j' || event.key.toLowerCase() === 'k')) {
        event.preventDefault()
        setActiveFlowIndex(index => Math.max(0, Math.min(filteredFlows.length - 1, index + (event.key.toLowerCase() === 'j' ? 1 : -1))))
      }
      if (event.key === '/') { event.preventDefault(); setSearchOpen(true) }
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [section, filteredFlows.length])

  return <div className="app-shell dark">
    <aside className={`sidebar ${mobileNav ? 'sidebar-open' : ''}`}>
      <div className="brand"><div className="brand-mark"><Activity size={19} strokeWidth={2.6}/></div><div><div className="brand-name">ARGOS<span>®</span></div><div className="brand-caption">NETWORK INTELLIGENCE</div></div><button className="icon-button sidebar-close" onClick={() => setMobileNav(false)} aria-label="Close navigation"><X size={17}/></button></div>
      <div className="workspace"><div className="workspace-icon"><Radio size={15}/></div><div className="workspace-copy"><strong>Local instance</strong><span>Default workspace</span></div><ChevronDown size={14} className="muted-icon"/></div>
      <nav className="nav-list" aria-label="Main navigation">
        {(['MONITOR','PROTOCOLS','SYSTEM'] as const).map(group => <div className="nav-group" key={group}><div className="nav-label">{group}</div>{nav.filter(item => item.group === group).map(item => { const Icon = item.icon; return <button key={item.id} className={`nav-item ${section === item.id ? 'active' : ''}`} onClick={() => { setSection(item.id); setMobileNav(false); setSelected(null) }}><Icon size={17}/><span>{item.label}</span>{'count' in item && <span className="nav-count">{item.count}</span>}</button> })}</div>)}
      </nav>
      <div className="sidebar-bottom"><div className="engine-card"><div className="engine-card-head"><span className="pulse-dot"/><span>ENGINE STATUS</span><span className="demo-tag">DEMO</span></div><strong>Simulation mode</strong><p>Illustrative telemetry only. No packets are being captured.</p><div className="engine-meta"><span>API connection</span><span className={apiState === 'online' ? 'text-green' : 'text-muted'}>{apiState === 'online' ? 'Reachable' : apiState === 'offline' ? 'Unavailable' : 'Not checked'}</span></div><button className="engine-link" onClick={verifyApi}>Check control plane <ExternalLink size={12}/></button></div><div className="user-row"><div className="avatar">AM</div><div className="user-copy"><strong>ARGOS Operator</strong><span>Local environment</span></div><MoreHorizontal size={17} className="muted-icon"/></div></div>
    </aside>
    {mobileNav && <button className="mobile-scrim" onClick={() => setMobileNav(false)} aria-label="Close menu"/>}
    <main className="main-area">
      <header className="topbar"><div className="topbar-left"><button className="icon-button mobile-menu" onClick={() => setMobileNav(true)} aria-label="Open navigation"><Menu size={19}/></button><div className="breadcrumb">ARGOS <span>/</span> <strong>{activeNav?.label ?? 'Overview'}</strong></div></div><div className="topbar-actions"><div className="connection-pill"><span className="pulse-dot"/><span>DEMO ENVIRONMENT</span></div><button className="search-trigger" onClick={() => setSearchOpen(true)}><Search size={15}/><span>Search anything...</span><kbd>⌘ K</kbd></button><div className="avatar top-avatar">AM</div></div></header>
      <div className="page-wrap">
        <div className="page-heading"><div><div className="eyebrow">NETWORK OBSERVABILITY <span className="eyebrow-line"/></div><h1>{section === 'overview' ? 'Network overview' : activeNav?.label}</h1><p>{section === 'overview' ? 'A real-time view of traffic, connections and protocol activity.' : section === 'flows' ? 'Inspect active connections and transport-layer metadata.' : `Explore parsed ${section.toUpperCase()} protocol events and metadata.`}</p></div><div className="heading-actions"><button className="button button-secondary" onClick={() => setTimeRange(timeRange === '30m' ? '1h' : timeRange === '1h' ? '6h' : '30m')}><Activity size={15}/>{timeRange}<ChevronDown size={14}/></button><button className="button button-primary" onClick={() => setSection('flows')}><Radio size={15}/>Explore traffic</button></div></div>
        <div className="notice"><div className="notice-icon"><ShieldCheck size={16}/></div><div><strong>Preview workspace</strong><span>Data shown is illustrative demo content. Live capture, HTTP API and WebSocket streaming are not yet connected to the current control plane.</span></div><button onClick={() => setSection('settings')}>Integration details <ArrowUpRight size={13}/></button></div>
        {section === 'overview' && <Overview onOpenFlows={() => setSection('flows')}/>}
        {section === 'flows' && <Flows flows={filteredFlows} query={query} setQuery={setQuery} protocolFilter={protocolFilter} setProtocolFilter={setProtocolFilter} selected={selected} setSelected={setSelected} streamPaused={streamPaused} setStreamPaused={setStreamPaused} activeFlowIndex={activeFlowIndex} setActiveFlowIndex={setActiveFlowIndex}/>}
        {section === 'http' && <ProtocolPage kind="HTTP" description="HTTP request metadata decoded from captured streams." empty="No live HTTP events. Connect a compatible stream API to populate this view."/>}
        {section === 'tls' && <ProtocolPage kind="TLS" description="TLS ClientHello metadata, server names and handshake observations." empty="No live TLS events. TLS decryption is outside the current project scope."/>}
        {section === 'dns' && <ProtocolPage kind="DNS" description="DNS questions, response metadata and query activity." empty="No live DNS events. Connect a compatible stream API to populate this view."/>}
        {section === 'settings' && <Settings apiState={apiState} verifyApi={verifyApi}/>}
        <footer className="footer"><span>ARGOS Studio <b>v0.1.0</b></span><span>Built for clarity. Engineered for performance.</span><a href="https://github.com/JIMP8989/ARGOS" target="_blank" rel="noreferrer">Documentation <ExternalLink size={12}/></a></footer>
      </div>
    </main>
    <Command.Dialog open={searchOpen} onOpenChange={setSearchOpen} label="ARGOS command palette" className="command-dialog">
      <div className="command-input"><Search size={17}/><Command.Input autoFocus placeholder="Search pages and actions..."/><kbd>ESC</kbd></div>
      <Command.List className="command-list"><Command.Empty className="command-empty">No matching command.</Command.Empty>
        <Command.Group heading="NAVIGATION" className="command-group">
          {nav.map(item => { const Icon=item.icon; return <Command.Item key={item.id} value={item.label} onSelect={() => { setSection(item.id); setSelected(null); setSearchOpen(false) }}><Icon size={16}/><span>{item.label}</span><kbd>↵</kbd></Command.Item> })}
        </Command.Group>
        <Command.Group heading="ACTIONS" className="command-group">
          <Command.Item value="Export sample flows CSV" onSelect={() => { exportFlowsCsv(filteredFlows); toast.success('CSV export started'); setSearchOpen(false) }}><Download size={16}/><span>Export visible flows</span></Command.Item>
          <Command.Item value="Check control plane API" onSelect={() => { void verifyApi().then(()=>toast.info('Connection check completed')); setSearchOpen(false) }}><Wifi size={16}/><span>Check control plane</span></Command.Item>
        </Command.Group>
      </Command.List><div className="command-foot">Navigate <span>↑ ↓</span> Select <span>↵</span> Close <span>esc</span></div>
    </Command.Dialog>}
    <AnimatePresence>{selected && <div className="inspector-backdrop" onClick={() => setSelected(null)}><motion.aside className="inspector" role="dialog" aria-modal="true" aria-label="Flow inspector" onClick={e => e.stopPropagation()} initial={{ x: 36, opacity: 0 }} animate={{ x: 0, opacity: 1 }} exit={{ x: 36, opacity: 0 }} transition={{ type: 'spring', stiffness: 360, damping: 34 }}><div className="inspector-head"><div><div className="eyebrow">FLOW INSPECTOR</div><h2>{selected.id}</h2></div><button className="icon-button" onClick={() => setSelected(null)} aria-label="Close inspector"><X size={18}/></button></div><div className="inspector-state"><span className="state-dot"/>{selected.state}</div><div className="detail-block"><label>ENDPOINTS</label><div className="endpoint"><span>SOURCE</span><strong>{selected.source}:{selected.sourcePort}</strong></div><div className="endpoint"><span>DESTINATION</span><strong>{selected.destination}:{selected.destinationPort}</strong></div></div><div className="detail-grid"><div><label>PROTOCOL</label><strong>{selected.protocol}</strong></div><div><label>AGE</label><strong>{selected.age}</strong></div><div><label>PACKETS</label><strong>{fmt(selected.packets)}</strong></div><div><label>TRANSFERRED</label><strong>{bytes(selected.bytes)}</strong></div></div><div className="inspector-note"><ShieldCheck size={16}/><span>Illustrative flow record. This is not a live packet capture.</span></div></motion.aside></div>}</AnimatePresence>
  </div>
} <div className="inspector-backdrop" onClick={() => setSelected(null)}><aside className="inspector" onClick={e => e.stopPropagation()}><div className="inspector-head"><div><div className="eyebrow">FLOW INSPECTOR</div><h2>{selected.id}</h2></div><button className="icon-button" onClick={() => setSelected(null)} aria-label="Close inspector"><X size={18}/></button></div><div className="inspector-state"><span className="state-dot"/>{selected.state}</div><div className="detail-block"><label>ENDPOINTS</label><div className="endpoint"><span>SOURCE</span><strong>{selected.source}:{selected.sourcePort}</strong></div><div className="endpoint"><span>DESTINATION</span><strong>{selected.destination}:{selected.destinationPort}</strong></div></div><div className="detail-grid"><div><label>PROTOCOL</label><strong>{selected.protocol}</strong></div><div><label>AGE</label><strong>{selected.age}</strong></div><div><label>PACKETS</label><strong>{fmt(selected.packets)}</strong></div><div><label>TRANSFERRED</label><strong>{bytes(selected.bytes)}</strong></div></div><div className="inspector-note"><ShieldCheck size={16}/><span>Illustrative flow record. This is not a live packet capture.</span></div></aside></div>}
  </div>
}

function Overview({ onOpenFlows }: { onOpenFlows: () => void }) {
  const t = demoTelemetry
  return <div className="content-stack">
    <div className="kpi-grid">
      <Kpi label="Throughput" value={t.throughputMbps.toFixed(1)} unit="Mbps" change="+8.2%" up detail="Aggregate traffic rate"/>
      <Kpi label="Packets / sec" value={fmt(t.packetsPerSecond)} unit="pps" change="+4.6%" up detail="Ingress + egress"/>
      <Kpi label="Active flows" value={fmt(t.activeFlows)} unit="flows" change="12 new" up detail="Currently tracked"/>
      <Kpi label="Kernel drops" value={fmt(t.droppedPackets)} unit="packets" change="0.00%" detail="Drop ratio"/>
    </div>
    <div className="dashboard-grid"><section className="panel traffic-panel"><div className="panel-heading"><div><h2>Traffic throughput</h2><p>Inbound and outbound bandwidth · Mbps</p></div></div><div className="chart-legend"><span><i className="legend-dot cyan"/>Inbound <b>742.8 Mbps</b></span><span><i className="legend-dot violet"/>Outbound <b>218.4 Mbps</b></span></div><div className="traffic-chart"><ResponsiveContainer width="100%" height="100%"><AreaChart data={trafficSeries} margin={{ top: 8, right: 8, left: -22, bottom: 0 }}><defs><linearGradient id="inboundFill" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stopColor="#37d6e8" stopOpacity={0.24}/><stop offset="95%" stopColor="#37d6e8" stopOpacity={0}/></linearGradient><linearGradient id="outboundFill" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stopColor="#818cf8" stopOpacity={0.2}/><stop offset="95%" stopColor="#818cf8" stopOpacity={0}/></linearGradient></defs><CartesianGrid stroke="#202a39" strokeDasharray="3 5" vertical={false}/><XAxis dataKey="time" tick={{ fill: '#657187', fontSize: 10 }} tickLine={false} axisLine={false} minTickGap={32}/><YAxis tick={{ fill: '#657187', fontSize: 10 }} tickLine={false} axisLine={false} tickFormatter={v => `${v}`}/><Tooltip contentStyle={{ background: '#111927', border: '1px solid #283447', borderRadius: 8, color: '#e6edf7', fontSize: 12 }} labelStyle={{ color: '#9aa8bc' }}/><Area type="monotone" dataKey="inbound" stroke="#37d6e8" strokeWidth={2} fill="url(#inboundFill)" activeDot={{ r: 4 }}/><Area type="monotone" dataKey="outbound" stroke="#818cf8" strokeWidth={2} fill="url(#outboundFill)" activeDot={{ r: 4 }}/></AreaChart></ResponsiveContainer></div><div className="chart-foot"><span><span className="pulse-dot"/> Sampled telemetry</span><span>Last 30 minutes</span></div></section>
      <section className="panel protocol-panel"><div className="panel-heading"><div><h2>Protocol distribution</h2><p>Share of observed packets</p></div></div><div className="donut-wrap"><ResponsiveContainer width="100%" height="100%"><PieChart><Pie data={protocolShare} dataKey="value" nameKey="name" innerRadius={66} outerRadius={88} paddingAngle={4} stroke="none">{protocolShare.map(p => <Cell key={p.name} fill={p.color}/>)}</Pie><Tooltip contentStyle={{ background: '#111927', border: '1px solid #283447', borderRadius: 8, color: '#e6edf7', fontSize: 12 }}/></PieChart></ResponsiveContainer><div className="donut-center"><strong>100%</strong><span>Traffic mix</span></div></div><div className="protocol-legend">{protocolShare.map(p => <div key={p.name}><span><i style={{ background: p.color }}/>{p.name}</span><strong>{p.value}%</strong></div>)}</div></section></div>
    <div className="lower-grid"><section className="panel flows-preview"><div className="panel-heading"><div><h2>Top network flows</h2><p>Highest-volume connections in this sample</p></div><button className="text-button" onClick={onOpenFlows}>View all <ArrowUpRight size={13}/></button></div><div className="mini-table"><div className="mini-row mini-head"><span>ENDPOINT</span><span>PROTOCOL</span><span>DATA</span></div>{demoFlows.slice(0,4).map(f => <div className="mini-row" key={f.id}><div className="endpoint-cell"><strong>{f.source}</strong><span>to {f.destination}</span></div><ProtocolBadge protocol={f.protocol}/><strong className="mono">{bytes(f.bytes)}</strong></div>)}</div></section><section className="panel events-panel"><div className="panel-heading"><div><h2>Recent activity</h2><p>Protocol observations</p></div><span className="live-label"><i/> DEMO</span></div><div className="event-list">{demoEvents.map((e, i) => <div className="event-item" key={e.time}><div className={`event-icon ${e.tone}`}>{e.type === 'TLS' ? <LockKeyhole size={14}/> : e.type === 'DNS' ? <Cable size={14}/> : e.type === 'HTTP' ? <Globe2 size={14}/> : <Network size={14}/>}</div><div className="event-copy"><strong>{e.title}</strong><span>{e.detail}</span></div><time>{e.time}</time></div>)}</div></section></div>
    <div className="capacity-note"><div><Gauge size={17}/><strong>Performance targets are design goals, not measured results.</strong><span>1 Gbps sustained · p99 under 15 ms · under 1 GB RSS at 10k flows</span></div><span className="target-tag">NOT YET VERIFIED</span></div>
  </div>
}
function Kpi({ label, value, unit, change, up, detail }: { label: string; value: string; unit: string; change: string; up?: boolean; detail: string }) {
  return <div className="panel kpi-card"><div className="kpi-top"><span>{label}</span><span className="kpi-info" title={detail}><CircleHelp size={14}/></span></div><div className="kpi-value">{value}<small>{unit}</small></div><div className="kpi-bottom"><span className={up ? 'trend-positive' : 'trend-neutral'}>{up && <ArrowUpRight size={12}/>} {change}</span><span>{detail}</span></div></div>
}
function ProtocolBadge({ protocol }: { protocol: string }) { return <span className={`protocol-badge ${protocol.toLowerCase()}`}>{protocol}</span> }
function exportFlowsCsv(flows: Flow[]) {
  const columns: (keyof Flow)[] = ['id','source','sourcePort','destination','destinationPort','protocol','state','bytes','packets','age']
  const quote = (value: string | number) => `"${String(value).replace(/"/g, '""')}"`
  const csv = [columns.join(','), ...flows.map(flow => columns.map(column => quote(flow[column])).join(','))].join('\r\n')
  const url = URL.createObjectURL(new Blob([csv], { type: 'text/csv;charset=utf-8' }))
  const anchor = document.createElement('a')
  anchor.href = url
  anchor.download = 'argos-sample-flows.csv'
  anchor.click()
  URL.revokeObjectURL(url)
}
function Flows({ flows, query, setQuery, protocolFilter, setProtocolFilter, selected, setSelected, streamPaused, setStreamPaused, activeFlowIndex, setActiveFlowIndex }: { flows: Flow[]; query: string; setQuery: (v: string) => void; protocolFilter: string; setProtocolFilter: (v: string) => void; selected: Flow | null; setSelected: (v: Flow | null) => void; streamPaused: boolean; setStreamPaused: (v: boolean) => void; activeFlowIndex: number; setActiveFlowIndex: (v: number) => void }) {
  const scrollRef = useRef<HTMLDivElement>(null)
  const virtualizer = useVirtualizer({ count: flows.length, getScrollElement: () => scrollRef.current, estimateSize: () => 43, overscan: 14 })
  useEffect(() => { const row = virtualizer.getVirtualItems().find(item => item.index === activeFlowIndex); if (row) virtualizer.scrollToIndex(activeFlowIndex, { align: 'auto' }) }, [activeFlowIndex, virtualizer])
  const visible = virtualizer.getVirtualItems()
  const top = visible[0]?.start ?? 0
  const bottom = virtualizer.getTotalSize() - (visible[visible.length - 1]?.end ?? 0)

  return <div className="content-stack"><div className="kpi-grid compact"><Kpi label="Visible flows" value={String(flows.length)} unit="flows" change="Filtered" detail="Current sample"/><Kpi label="Tracked packets" value={fmt(flows.reduce((a,f)=>a+f.packets,0))} unit="packets" change="Sample" detail="Across visible flows"/><Kpi label="Transferred" value={bytes(flows.reduce((a,f)=>a+f.bytes,0))} unit="" change="Sample" detail="Across visible flows"/><Kpi label="Protocols" value={String(new Set(flows.map(f=>f.protocol)).size)} unit="types" change="Observed" detail="In visible records"/></div><section className="panel table-panel"><div className="table-toolbar"><div className="table-search"><Search size={15}/><input id="global-search" value={query} onChange={e=>setQuery(e.target.value)} placeholder="Filter by IP, protocol or flow ID..."/><kbd>⌘ /</kbd></div><select value={protocolFilter} onChange={e=>setProtocolFilter(e.target.value)} aria-label="Filter protocol"><option>All protocols</option><option>TCP</option><option>HTTP</option><option>TLS</option><option>DNS</option></select><button className="button button-secondary small" onClick={() => exportFlowsCsv(flows)}><Download size={14}/> Export CSV</button></div><div className="table-scroll virtual-flow-scroll" ref={scrollRef} onMouseEnter={() => setStreamPaused(true)} onMouseLeave={() => setStreamPaused(false)} onFocus={() => setStreamPaused(true)} onBlur={event => { if (!event.currentTarget.contains(event.relatedTarget as Node)) setStreamPaused(false) }}>
<table><thead><tr><th>FLOW ID</th><th>SOURCE</th><th>DESTINATION</th><th>PROTOCOL</th><th>STATE</th><th>PACKETS</th><th>TRANSFERRED</th><th>AGE</th></tr></thead><tbody>
{top > 0 && <tr aria-hidden="true"><td colSpan={8} style={{height:top,padding:0,border:0}}/></td></tr>}
{visible.map(item => { const f=flows[item.index]; return <tr key={f.id} style={{height:item.size}} className={selected?.id===f.id?'selected-row':''} onClick={()=>{setActiveFlowIndex(item.index);setSelected(f)}} tabIndex={0} aria-label={`Flow ${f.id}, ${f.protocol}, ${f.state}`} onKeyDown={e=>e.key==='Enter'&&setSelected(f)}><td className="mono id-cell">{f.id}</td><td className="mono">{f.source}<small>:{f.sourcePort}</small></td><td className="mono">{f.destination}<small>:{f.destinationPort}</small></td><td><ProtocolBadge protocol={f.protocol}/></td><td><span className="state-cell"><i className={f.state==='ESTABLISHED'?'state-dot':'state-dot idle'}/>{f.state}</span></td><td className="mono">{fmt(f.packets)}</td><td className="mono">{bytes(f.bytes)}</td><td className="mono muted-text">{f.age}</td></tr> })}
{bottom > 0 && <tr aria-hidden="true"><td colSpan={8} style={{height:bottom,padding:0,border:0}}/></td></tr>}
</tbody></table>{flows.length===0&&<div className="empty-state"><Search size={22}/><strong>No matching flows</strong><span>Try another IP address or protocol filter.</span></div>}</div><div className="table-footer"><span>Showing <b>{flows.length}</b> sample records · virtual window {visible.length}</span><span className={streamPaused ? "stream-state paused" : "stream-state"}>{streamPaused ? "PAUSED ON HOVER" : "DEMO STREAM · NO LIVE FEED"}</span></div></section></div>
}
function ProtocolPage({ kind, description, empty }: { kind: string; description: string; empty: string }) {
  return <div className="content-stack"><section className="panel protocol-intro"><div className="protocol-intro-icon">{kind==='HTTP'?<Globe2/>:kind==='TLS'?<LockKeyhole/>:<Cable/>}</div><div><div className="eyebrow">{kind} PROTOCOL ANALYZER</div><h2>{kind} observability</h2><p>{description}</p></div><span className="demo-tag">PREVIEW</span></section><section className="panel empty-protocol"><div className="empty-graphic"><Layers3 size={26}/></div><h3>Waiting for protocol events</h3><p>{empty}</p><div className="integration-callout"><Sparkles size={15}/><span>UI surface is scaffolded. Event schema and stream transport must be implemented in the control plane before live data can appear.</span></div></section></div>
}
function Settings({ apiState, verifyApi }: { apiState: string; verifyApi: () => void }) {
  return <div className="content-stack settings-grid"><section className="panel settings-card"><div className="panel-heading"><div><h2>Control plane connection</h2><p>Configure the local ARGOS API endpoint.</p></div><span className="demo-tag">NOT INTEGRATED</span></div><label className="field-label">API BASE URL</label><input className="settings-input" value={import.meta.env.VITE_ARGOS_API_URL || 'http://127.0.0.1:7777'} readOnly/><p className="field-help">Set VITE_ARGOS_API_URL in .env.local. The current .NET control plane is CLI-only and does not expose REST or WebSocket endpoints.</p><div className="settings-status"><span>Last connection check</span><strong className={apiState==='online'?'text-green':apiState==='offline'?'text-red':'text-muted'}>{apiState==='online'?'Reachable':apiState==='offline'?'Unreachable':'Not checked'}</strong></div><button className="button button-primary" onClick={verifyApi}><Wifi size={15}/> Test connection</button></section><section className="panel settings-card"><div className="panel-heading"><div><h2>Runtime mode</h2><p>Data provenance and display behavior.</p></div></div><div className="mode-row"><div className="mode-icon"><Activity size={17}/></div><div><strong>Demo / simulation</strong><span>Static sample records. No network packets are captured.</span></div><span className="demo-tag">ACTIVE</span></div><div className="mode-row"><div className="mode-icon"><Zap size={17}/></div><div><strong>Live capture</strong><span>Requires a future API adapter and native capture session lifecycle.</span></div><span className="status-pill">UNAVAILABLE</span></div><div className="mode-row"><div className="mode-icon"><ShieldCheck size={17}/></div><div><strong>Passive monitoring</strong><span>ARGOS is designed for observation, not traffic modification.</span></div><span className="status-pill green">DESIGN</span></div></section><section className="panel settings-card wide"><div className="panel-heading"><div><h2>Integration contract</h2><p>Recommended API surface before enabling live UI features.</p></div></div><div className="contract-list"><div><code>GET /health</code><span>Readiness, version, ABI version and backend capability.</span></div><div><code>GET /v1/interfaces</code><span>Available capture interfaces and backend support.</span></div><div><code>POST /v1/capture/sessions</code><span>Start/stop lifecycle with explicit interface and bounded capture options.</span></div><div><code>GET /v1/flows</code><span>Cursor pagination, filters and stable flow identifiers.</span></div><div><code>WS /v1/stream</code><span>Versioned event envelope, backpressure and reconnect cursor.</span></div><div><code>GET /metrics</code><span>Prometheus exposition, only when exporter is implemented.</span></div></div><p className="field-help">These endpoints are a proposed integration contract, not implemented endpoints. They preserve the boundary: Studio talks to the C# control plane; the control plane talks to the native engine through the versioned C ABI.</p></section></div>
}
export default App

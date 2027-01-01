const base = (import.meta.env.VITE_ARGOS_API_URL as string | undefined)?.replace(/\/$/, '')
export const apiConfigured = Boolean(base)
export async function checkApi(): Promise<{ ok: boolean; message: string }> {
  if (!base) return { ok: false, message: 'API URL not configured' }
  try {
    const response = await fetch(`${base}/health`, { signal: AbortSignal.timeout(2500) })
    if (!response.ok) return { ok: false, message: `Control plane returned HTTP ${response.status}` }
    return { ok: true, message: 'Control plane reachable' }
  } catch {
    return { ok: false, message: 'No compatible /health endpoint detected' }
  }
}

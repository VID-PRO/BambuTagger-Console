import { ArrowLeftRight, Monitor, Printer, Radio, Wifi, WifiOff } from 'lucide-react';
import { formatUptime, stateLabelDe, stateTone } from '../lib/format';
import { useViewBuddy } from '../lib/store';
import { Badge, Spinner } from './ui';
import { SignalBars } from './SignalBars';
import { ViewBuddyDisplayPreview } from './ViewBuddyDisplayPreview';

export function ConnectionPill() {
  const k = useViewBuddy();
  if (k.mode === 'demo') return <Badge tone="warning" dot>DEMO-MODUS</Badge>;
  if (!k.connected) return <Badge tone="danger" dot>GETRENNT</Badge>;
  return <Badge tone="accent" dot>{k.mode === 'remote' ? 'REMOTE ONLINE' : 'VIEWBUDDY ONLINE'}</Badge>;
}

/** Sticky right-hand live status rail (also used in the mobile drawer). */
export function ViewBuddyRail({ compact = false }: { compact?: boolean }) {
  const k = useViewBuddy();
  const s = k.status;
  if (!s) {
    return (
      <aside className={`preview-card card ${compact ? 'is-compact' : ''}`} aria-label="ViewBuddy-Status">
        <div className="preview-placeholder">
          <Spinner size={26} />
        </div>
      </aside>
    );
  }

  const n = s.network;
  const m = s.meta;
  const printers = s.printers;
  const configured = k.config?.printerCount ?? printers.length;
  const running = printers.filter((p) => (p.state || '').toUpperCase() === 'RUNNING').length;
  const addr = n.staConnected ? n.ip : n.apIp || '—';
  const connectedToPrinter = configured > 0;

  return (
    <aside className={`preview-card card ${compact ? 'is-compact' : ''}`} aria-label="ViewBuddy-Status">
      <header className="preview-head">
        <div>
          <div className="preview-kicker">LIVE-STATUS</div>
          <div className="preview-title">{compact ? 'Status' : 'ViewBuddy-Status'}</div>
        </div>
        <ConnectionPill />
      </header>

      <ViewBuddyDisplayPreview status={s} config={k.config} />
      <div className="preview-divider" />

      <div className="gw-flow" aria-label="Verbindungsweg">
        <div className={`gw-node ${connectedToPrinter ? 'is-on' : 'is-off'}`}>
          <span className="gw-node-icon"><Printer size={18} /></span>
          <span className="gw-node-copy">
            <strong>Drucker</strong>
            <span>{configured > 0 ? `${configured} konfiguriert` : 'Nicht eingerichtet'}</span>
          </span>
        </div>
        <div className="gw-link-line" aria-hidden="true">
          <span className={`gw-link-dot ${connectedToPrinter ? 'is-on' : ''}`} />
          <ArrowLeftRight size={14} />
          <span className={`gw-link-dot ${connectedToPrinter ? 'is-on' : ''}`} />
        </div>
        <div className="gw-node is-on">
          <span className="gw-node-icon"><Monitor size={18} /></span>
          <span className="gw-node-copy">
            <strong>ViewBuddy</strong>
            <span>{addr}</span>
          </span>
        </div>
      </div>

      <div className="gw-status-row">
        <div className="gw-status-tile">
          <span className="gw-tile-label">WLAN</span>
          {n.staConnected ? (
            <>
              <strong className="gw-tile-value">{n.ssid}</strong>
              <span className="gw-tile-sub">
                <SignalBars rssi={n.rssi} size="sm" /> {n.rssi} dBm
              </span>
            </>
          ) : (
            <>
              <strong className="gw-tile-value">{n.apActive ? 'Hotspot-Modus' : 'Getrennt'}</strong>
              <span className="gw-tile-sub">
                {n.apActive ? <Wifi size={13} /> : <WifiOff size={13} />} {n.apActive ? n.apSsid : 'Kein WLAN'}
              </span>
            </>
          )}
        </div>
        <div className="gw-status-tile">
          <span className="gw-tile-label">DRUCKER</span>
          <strong className={`gw-tile-value ${running > 0 ? 'tone-text-accent' : ''}`}>
            {running > 0 ? `${running} im Druck` : configured > 0 ? 'Bereit' : '—'}
          </strong>
          <span className="gw-tile-sub">
            <Radio size={13} />
            {configured > 0 ? `${configured} von max. 4 Geräten` : 'Noch nicht eingerichtet'}
          </span>
        </div>
      </div>

      <div className="preview-divider" />

      {printers.length === 0 ? (
        <p className="preview-note">
          Noch keine Drucker konfiguriert. <a className="inline-link" href="#/printer">Jetzt einrichten</a>
        </p>
      ) : (
        <div className="console-rail-list">
          {printers.map((p) => (
            <div key={p.idx} className="console-rail-row">
              <span className="console-rail-icon"><Printer size={15} /></span>
              <span className="console-rail-copy">
                <strong>{p.name || `Drucker ${p.idx + 1}`}</strong>
                <span>{p.job_name || (p.layer_total > 0 ? `Schicht ${p.layer_cur}/${p.layer_total}` : stateLabelDe(p.state))}</span>
              </span>
              <Badge tone={stateTone(p.state)}>{p.state === 'RUNNING' ? `${p.progress}%` : stateLabelDe(p.state)}</Badge>
            </div>
          ))}
        </div>
      )}

      <div className="preview-divider" />

      <div className="gw-mini-meta">
        <div>
          <span>Adresse</span>
          <strong className="mono">{addr}</strong>
        </div>
        <div>
          <span>Hostname</span>
          <strong className="mono">{n.hostname}.local</strong>
        </div>
        <div>
          <span>Firmware</span>
          <strong>v{m.version}</strong>
        </div>
        <div>
          <span>Laufzeit</span>
          <strong>{formatUptime(m.uptimeSec)}</strong>
        </div>
      </div>

      <p className="preview-note">
        {k.mode === 'demo'
          ? 'Live-Simulation im Browser. Über „Gerät verbinden“ spiegelst du eine echte ViewBuddy.'
          : 'Spiegelt den Zustand deiner BambuTagger-ViewBuddy in Echtzeit.'}
      </p>
    </aside>
  );
}

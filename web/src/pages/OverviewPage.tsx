import { ArrowRight, BookOpen, Copy, Cpu, Monitor, Printer, RefreshCw, Wifi } from 'lucide-react';
import { PageHeader, PageLoading } from '../components/PageHeader';
import { PrinterCard } from '../components/PrinterCard';
import { Badge, Button, Callout, Card, MetaRow } from '../components/ui';
import { formatUptime } from '../lib/format';
import { useViewBuddy } from '../lib/store';

function StatTile({
  label,
  value,
  sub,
  tone,
}: {
  label: string;
  value: React.ReactNode;
  sub?: React.ReactNode;
  tone?: 'accent' | 'warning' | 'danger';
}) {
  return (
    <div className="stat-tile">
      <div className="stat-label">{label}</div>
      <div className={`stat-value ${tone ? `tone-text-${tone}` : ''}`}>{value}</div>
      {sub && <div className="stat-sub">{sub}</div>}
    </div>
  );
}

export function OverviewPage() {
  const k = useViewBuddy();
  const s = k.status;
  if (!s) return <PageLoading />;

  const n = s.network;
  const m = s.meta;
  const printers = s.printers;
  const configured = k.config?.printerCount ?? printers.length;
  const running = printers.filter((p) => (p.state || '').toUpperCase() === 'RUNNING').length;
  const addr = n.staConnected ? n.ip : n.apActive ? n.apIp || '192.168.4.1' : '';

  const copy = async (text: string, label: string) => {
    if (!text) return;
    try {
      await navigator.clipboard.writeText(text);
      k.toast(`${label} kopiert: ${text}`, 'ok');
    } catch {
      k.toast(`Kopieren nicht möglich – bitte manuell übernehmen: ${text}`, 'info');
    }
  };

  const statusBadge =
    k.mode === 'demo' ? (
      <Badge tone="warning" dot>Demo-Modus</Badge>
    ) : n.staConnected ? (
      <Badge tone="accent" dot>Online</Badge>
    ) : n.apActive ? (
      <Badge tone="warning" dot>Hotspot-Modus</Badge>
    ) : (
      <Badge tone="danger" dot>Offline</Badge>
    );

  return (
    <>
      <PageHeader
        eyebrow="ÜBERSICHT · LIVE-DASHBOARD"
        title={
          <>
            Deine Drucker. <span className="accent">Alle im Blick.</span>
          </>
        }
        lead="Die BambuTagger-ViewBuddy zeigt Status, Fortschritt und Vorschau deiner Bambu-Lab-Drucker – auf dem Touchdisplay und in dieser Web-Oberfläche."
      />

      {!n.staConnected && n.apActive && (
        <Callout tone="info" title="Hotspot-Modus aktiv">
          Verbinde dein Gerät mit dem WLAN <strong>{n.apSsid}</strong> (offen, ohne Passwort) und öffne <code>http://{n.apIp || '192.168.4.1'}</code>. Unter{' '}
          <a className="inline-link" href="#/network">
            Netzwerk <ArrowRight size={13} />
          </a>{' '}
          richtest du dein Heim-WLAN ein.
        </Callout>
      )}

      <Card className="hero-status">
        <div className="hero-status-top">
          <div>
            <div className="eyebrow">VIEWBUDDY</div>
            <h2 className="hero-name">BambuTagger-ViewBuddy</h2>
            <div className="muted small">
              v{m.version} · {n.hostname}.local
            </div>
          </div>
          <div className="hero-status-right">
            {statusBadge}
            {addr && (
              <Button variant="outline" size="sm" icon={<Copy size={14} />} onClick={() => void copy(addr, 'Adresse')}>
                IP kopieren
              </Button>
            )}
          </div>
        </div>

        {!n.staConnected && n.apActive ? (
          <Callout tone="info" title="Ersteinrichtung über den Hotspot">
            Öffne der ViewBuddy im Browser unter <code>http://{n.apIp || '192.168.4.1'}</code> und trage auf der Netzwerk-Seite dein 2,4-GHz-WLAN ein. Danach startet der ViewBuddy neu und verbindet sich mit deinem Heimnetz.
          </Callout>
        ) : configured === 0 ? (
          <Callout tone="info" title="Noch keine Drucker eingerichtet">
            Trage auf der Drucker-Seite bis zu vier Bambu-Lab-Drucker mit IP-Adresse, Seriennummer und Zugangscode ein.{' '}
            <a className="inline-link" href="#/printer">
              Drucker einrichten <ArrowRight size={13} />
            </a>
          </Callout>
        ) : (
          <Callout tone="success" title="ViewBuddy ist bereit">
            {configured === 1 ? 'Dein Drucker ist' : `Deine ${configured} Drucker sind`} eingerichtet. Der Live-Status wird im Sekundentakt aktualisiert – auf dem Display und in dieser Ansicht.
          </Callout>
        )}

        <div className="meta-grid">
          <MetaRow label="Hostname" value={`${n.hostname}.local`} mono />
          <MetaRow label="IP-Adresse" value={addr || '—'} mono />
          <MetaRow
            label="WLAN"
            value={n.staConnected ? `${n.ssid} · ${n.rssi} dBm` : n.apActive ? `Hotspot: ${n.apSsid}` : 'Nicht verbunden'}
          />
          <MetaRow label="Drucker" value={configured === 0 ? 'Nicht eingerichtet' : `${configured} konfiguriert`} />
          <MetaRow label="Aktiv" value={running > 0 ? `${running} im Druck` : 'Kein aktiver Druckauftrag'} />
          <MetaRow label="Firmware" value={`v${m.version}`} />
        </div>
      </Card>

      <div className="stat-grid">
        <StatTile
          label="Drucker"
          value={configured}
          sub={configured > 0 ? `maximal 4 Geräte möglich` : 'Noch nicht eingerichtet'}
          tone={configured > 0 ? 'accent' : undefined}
        />
        <StatTile
          label="Im Druck"
          value={running}
          sub={running > 0 ? 'Aktive Druckaufträge' : 'Alle Drucker bereit'}
          tone={running > 0 ? 'accent' : undefined}
        />
        <StatTile
          label="WLAN-Signal"
          value={n.staConnected ? `${n.rssi} dBm` : '—'}
          sub={n.staConnected ? n.ssid : n.apActive ? 'Hotspot-Modus' : 'Kein WLAN'}
        />
        <StatTile label="Laufzeit" value={formatUptime(m.uptimeSec)} sub="Seit dem letzten Start" />
      </div>

      <section className="printer-section" aria-label="Live-Drucker">
        <div className="printer-section-head">
          <div>
            <div className="eyebrow">LIVE-DRUCKER</div>
            <h2 className="section-title">Status deiner Drucker</h2>
          </div>
          <span className="muted small inline-flex gap-xs">
            <RefreshCw size={13} /> Aktualisiert im Sekundentakt
          </span>
        </div>

        {printers.length === 0 ? (
          <Card>
            <Callout tone="info" title="Keine Drucker konfiguriert">
              Sobald du einen Drucker einträgst, erscheinen hier Fortschritt, Temperaturen und Vorschau.{' '}
              <a className="inline-link" href="#/printer">
                Zu den Druckerdaten <ArrowRight size={13} />
              </a>
            </Callout>
          </Card>
        ) : (
          <div className="console-printer-grid">
            {printers.map((p) => (
              <PrinterCard key={p.idx} printer={p} />
            ))}
          </div>
        )}
      </section>

      <div className="two-col">
        <Card
          eyebrow="SCHNELLZUGRIFF"
          title="Alles an einem Ort"
          subtitle="Einstellungen, Netzwerk und Firmware direkt über die Weboberfläche verwalten."
        >
          <p className="card-text">
            Der ViewBuddy verbindet sich direkt mit deinen Druckern im lokalen Netzwerk – ohne Cloud-Konto. Die Touch-Oberfläche und diese Web-Ansicht nutzen dieselben Daten.
          </p>
          <div className="hero-actions">
            <a className="btn btn-primary btn-md" href="#/printer">
              <Printer size={16} />
              <span>Drucker einrichten</span>
            </a>
            <a className="btn btn-ghost btn-md" href="#/network">
              <Wifi size={16} />
              <span>Netzwerk &amp; WLAN</span>
            </a>
            <a className="btn btn-ghost btn-md" href="#/firmware">
              <Cpu size={16} />
              <span>Firmware &amp; Update</span>
            </a>
            <a className="btn btn-ghost btn-md" href="#/guide">
              <BookOpen size={16} />
              <span>Anleitung</span>
            </a>
          </div>
          {s.ota.error && (
            <Callout tone="danger" title="Letztes Update fehlgeschlagen">
              {s.ota.error}
            </Callout>
          )}
        </Card>

        <Card
          eyebrow="GUT ZU WISSEN"
          title="ViewBuddy & Display"
          subtitle="Die wichtigsten Details zur Einrichtung und zum Betrieb."
        >
          <div className="help-grid">
            <div className="help-item">
              <span className="help-icon"><Monitor size={16} /></span>
              <div>
                <strong>Touch &amp; Web synchron</strong>
                <span className="muted small">Display und Weboberfläche zeigen denselben Live-Status. Einstellungen lassen sich bequem im Browser vornehmen.</span>
              </div>
            </div>
            <div className="help-item">
              <span className="help-icon"><Printer size={16} /></span>
              <div>
                <strong>Bis zu vier Drucker</strong>
                <span className="muted small">Jeder konfigurierte Drucker erhält im Dashboard eine eigene Karte mit Fortschritt, Temperaturen und Vorschau.</span>
              </div>
            </div>
            <div className="help-item">
              <span className="help-icon"><Cpu size={16} /></span>
              <div>
                <strong>Updates aus GitHub</strong>
                <span className="muted small">Neue Firmware wird direkt aus dem GitHub-Release geladen und ohne USB-Kabel installiert.</span>
              </div>
            </div>
          </div>
        </Card>
      </div>
    </>
  );
}

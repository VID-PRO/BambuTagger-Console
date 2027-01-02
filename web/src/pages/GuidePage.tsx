import { ArrowRight, Check, CircleAlert, Copy, Monitor, Printer, Router, ShieldCheck, Wifi } from 'lucide-react';
import { PageHeader, PageLoading } from '../components/PageHeader';
import { Badge, Button, Callout, Card } from '../components/ui';
import { useViewBuddy } from '../lib/store';

export function GuidePage() {
  const k = useViewBuddy();
  const s = k.status;
  if (!s) return <PageLoading />;

  const n = s.network;
  const m = s.meta;
  const configured = k.config?.printerCount ?? s.printers.length;
  const addr = n.staConnected ? n.ip : n.apIp || '192.168.4.1';
  const hostname = n.hostname || 'bambutagger-viewbuddy';

  const copy = async (text: string, label: string) => {
    try {
      await navigator.clipboard.writeText(text);
      k.toast(`${label} kopiert: ${text}`, 'ok');
    } catch {
      k.toast(`Kopieren nicht möglich: ${text}`, 'info');
    }
  };

  const steps = [
    {
      title: 'Mit der ViewBuddy verbinden',
      body: (
        <>
          Verbinde deinen Computer mit dem WLAN <strong>{n.apSsid || 'BambuTagger-ViewBuddy'}</strong> (Passwort <code>987654321</code>) – oder mit demselben Heimnetzwerk wie der ViewBuddy. Öffne anschließend{' '}
          <code>http://{hostname}.local</code> oder <code>http://{addr}</code> im Browser.
        </>
      ),
    },
    {
      title: 'Drucker eintragen',
      body: (
        <>
          Auf der{' '}
          <a className="inline-link" href="#/printer">
            Drucker-Seite <ArrowRight size={13} />
          </a>{' '}
          trägst du bis zu vier Bambu-Lab-Drucker mit IP-Adresse, Seriennummer und Zugangscode ein. Der LAN-Only-Modus der Drucker muss aktiv sein. Im Hotspot-Modus lohnt sich das vor dem WLAN-Wechsel.
        </>
      ),
    },
    {
      title: 'WLAN einrichten',
      body: (
        <>
          Öffne die{' '}
          <a className="inline-link" href="#/network">
            Netzwerk-Seite <ArrowRight size={13} />
          </a>{' '}
          und trage dein 2,4-GHz-Heimnetzwerk ein. Speichere – der ViewBuddy startet danach neu und verbindet sich mit dem WLAN.
        </>
      ),
    },
    {
      title: 'Live-Status prüfen',
      body: (
        <>
          Auf der{' '}
          <a className="inline-link" href="#/">
            Übersicht <ArrowRight size={13} />
          </a>{' '}
          erscheint für jeden Drucker eine Live-Karte mit Fortschritt, Temperaturen, Schicht und Vorschau. Dieselben Daten siehst du auf dem Touchdisplay der ViewBuddy.
        </>
      ),
    },
    {
      title: 'Firmware aktuell halten',
      body: (
        <>
          Unter{' '}
          <a className="inline-link" href="#/firmware">
            Firmware <ArrowRight size={13} />
          </a>{' '}
          prüfst du das neueste GitHub-Release und installierst es direkt über die Weboberfläche. Der ViewBuddy startet danach automatisch neu.
        </>
      ),
    },
  ];

  return (
    <>
      <PageHeader
        eyebrow="ANLEITUNG · EINRICHTUNG & BETRIEB"
        title={
          <>
            In wenigen Schritten <span className="accent">einsatzbereit.</span>
          </>
        }
        lead="So richtest du WLAN, Drucker und Firmware der BambuTagger-ViewBuddy ein – ganz ohne Cloud-Konto oder zusätzliche Software."
      />

      <Card
        eyebrow="VERBINDUNGSDATEN"
        title="Zugriff auf der ViewBuddy"
        subtitle="Diese Werte verwendest du für Browser, Hotspot und Updates."
        action={
          <Button variant="outline" size="sm" icon={<Copy size={14} />} onClick={() => void copy(addr, 'ViewBuddy-Adresse')}>
            Adresse kopieren
          </Button>
        }
      >
        <div className="gw-port-grid">
          <div className="gw-port-card">
            <span className="gw-port-icon"><Monitor size={18} /></span>
            <div className="gw-port-copy">
              <strong>Weboberfläche</strong>
              <span className="muted small">Im Heimnetz per mDNS oder IP-Adresse</span>
              <code className="gw-port-value">http://{hostname}.local</code>
            </div>
            <button type="button" className="icon-btn gw-copy-btn" aria-label="Web-Adresse kopieren" onClick={() => void copy(`http://${hostname}.local`, 'Web-Adresse')}>
              <Copy size={14} />
            </button>
          </div>
          <div className="gw-port-card">
            <span className="gw-port-icon"><Wifi size={18} /></span>
            <div className="gw-port-copy">
              <strong>Aktuelle Adresse</strong>
              <span className="muted small">{n.staConnected ? 'Heimnetzwerk (STA)' : n.apActive ? 'Hotspot (AP)' : 'Nicht verbunden'}</span>
              <code className="gw-port-value">http://{addr}</code>
            </div>
            <button type="button" className="icon-btn gw-copy-btn" aria-label="Aktuelle Adresse kopieren" onClick={() => void copy(`http://${addr}`, 'Aktuelle Adresse')}>
              <Copy size={14} />
            </button>
          </div>
          <div className="gw-port-card">
            <span className="gw-port-icon"><Router size={18} /></span>
            <div className="gw-port-copy">
              <strong>Hotspot zur Einrichtung</strong>
              <span className="muted small">WPA2-Passwort <code>987654321</code> · nur ohne WLAN-Daten</span>
              <code className="gw-port-value">{n.apSsid || 'BambuTagger-ViewBuddy'}</code>
            </div>
          </div>
          <div className="gw-port-card">
            <span className="gw-port-icon"><ShieldCheck size={18} /></span>
            <div className="gw-port-copy">
              <strong>GitHub-Release</strong>
              <span className="muted small">Firmware-Updates direkt aus dem Repository</span>
              <code className="gw-port-value">VID-PRO/BambuTagger-ViewBuddy</code>
            </div>
          </div>
        </div>
        <div className="gw-meta-strip">
          <span><strong>Hostname:</strong> <code>{hostname}.local</code></span>
          <span><strong>Drucker:</strong> {configured} konfiguriert</span>
          <span><strong>Firmware:</strong> v{m.version}</span>
          <span><strong>Modus:</strong> {n.staConnected ? 'WLAN' : n.apActive ? 'Hotspot' : 'Offline'}</span>
        </div>
      </Card>

      <div className="two-col">
        <Card eyebrow="EINRICHTUNG" title="Schritt für Schritt" subtitle="Vom ersten Verbinden bis zur Live-Ansicht.">
          <ol className="guide-steps">
            {steps.map((step, i) => (
              <li key={step.title} className="guide-step">
                <span className="guide-step-num">{i + 1}</span>
                <div className="guide-step-body">
                  <strong>{step.title}</strong>
                  <p>{step.body}</p>
                </div>
              </li>
            ))}
          </ol>
        </Card>

        <div className="stack-col">
          <Card eyebrow="HINWEIS" title="Lokal und ohne Cloud" action={<Badge tone="accent">Nur LAN</Badge>}>
            <p className="card-text">
              Der ViewBuddy verbindet sich per MQTT direkt mit deinen Bambu-Lab-Druckern. Zugangscodes und WLAN-Daten bleiben lokal auf dem Gerät gespeichert und werden nicht an einen Cloud-Dienst übertragen.
            </p>
            <Callout tone="info" title="Touchdisplay &amp; Web">
              Das Display des ViewBuddy und diese Weboberfläche zeigen denselben Status. Die Einrichtung von WLAN, Druckern und Updates funktioniert bequem im Browser.
            </Callout>
          </Card>

          <Card eyebrow="FEHLERSUCHE" title="Verbindung klappt nicht?">
            <ul className="guide-checks">
              <li><CircleAlert size={14} /> <span><strong>LAN-Modus aktiv?</strong> Einstellungen → Netzwerk → LAN-Modus muss eingeschaltet sein.</span></li>
              <li><CircleAlert size={14} /> <span><strong>Gleiches Netzwerk?</strong> ViewBuddy und Drucker müssen im selben 2,4-GHz-WLAN sein.</span></li>
              <li><CircleAlert size={14} /> <span><strong>Daten korrekt?</strong> Seriennummer und Zugangscode mit den Angaben am Drucker abgleichen.</span></li>
              <li><CircleAlert size={14} /> <span><strong>Falsche IP?</strong> Die IP-Adresse des Druckers findest du unter Einstellungen → Netzwerk.</span></li>
              <li><Check size={14} /> <span><strong>Zugangscode:</strong> Immer den Code des Druckers verwenden; der ViewBuddy speichert ihn nur lokal.</span></li>
            </ul>
          </Card>

          <Card eyebrow="DRUCKER-EINSTELLUNGEN" title="Wo finde ich was?">
            <div className="gw-table-wrap">
              <table className="param-table">
                <thead>
                  <tr>
                    <th>Einstellung</th>
                    <th>Fundort am Drucker</th>
                  </tr>
                </thead>
                <tbody>
                  <tr><td>IP-Adresse</td><td>Einstellungen → Netzwerk → IP-Adresse</td></tr>
                  <tr><td>Zugangscode</td><td>Einstellungen → Netzwerk → Zugangscode</td></tr>
                  <tr><td>Seriennummer</td><td>Einstellungen → Allgemein → Geräteinfo</td></tr>
                  <tr><td>LAN-Modus</td><td>Einstellungen → Netzwerk → LAN-Modus (muss AN sein)</td></tr>
                </tbody>
              </table>
            </div>
            <div className="hero-actions">
              <a className="btn btn-primary btn-md" href="#/printer">
                <Printer size={16} />
                <span>Zu den Druckerdaten</span>
              </a>
            </div>
          </Card>
        </div>
      </div>
    </>
  );
}

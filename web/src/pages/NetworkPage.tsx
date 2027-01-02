import { useEffect, useState } from 'react';
import { ExternalLink, Globe, Router, Save, Wifi, WifiOff } from 'lucide-react';
import { PageHeader, PageLoading } from '../components/PageHeader';
import { SignalBars } from '../components/SignalBars';
import { Badge, Button, Callout, Card, MetaRow, TextField } from '../components/ui';
import { useViewBuddy } from '../lib/store';

export function NetworkPage() {
  const k = useViewBuddy();
  const s = k.status;
  const w = k.config?.wifi;

  const [ssid, setSsid] = useState('');
  const [pass, setPass] = useState('');
  const [touched, setTouched] = useState(false);
  const [saving, setSaving] = useState(false);

  useEffect(() => {
    if (!w) return;
    setSsid(w.ssid || '');
    setTouched(false);
  }, [w?.ssid]);

  if (!s || !w) return <PageLoading />;
  const n = s.network;
  const hostname = n.hostname || w.hostname || 'bambutagger-viewbuddy';
  const ssidError = touched && !ssid.trim() ? 'Bitte einen WLAN-Namen (SSID) angeben.' : undefined;
  const canSave = Boolean(ssid.trim() && !saving);

  const saveWifi = async () => {
    setTouched(true);
    if (!ssid.trim() || saving) return;
    setSaving(true);
    try {
      const payload: Parameters<typeof k.updateWifi>[0] = { ssid: ssid.trim() };
      if (pass.length > 0) payload.pass = pass;
      await k.updateWifi(payload);
      setPass('');
    } catch {
      /* toast shown by store */
    } finally {
      setSaving(false);
    }
  };

  return (
    <>
      <PageHeader
        eyebrow="NETZWERK · WLAN & HOTSPOT"
        title={
          <>
            Verbunden. <span className="accent">Und immer erreichbar.</span>
          </>
        }
        lead="Der ViewBuddy arbeitet im 2,4-GHz-WLAN deines Heimnetzes. Ohne gespeicherte WLAN-Daten startet sie als eigener Hotspot für die Ersteinrichtung."
      />

      <Card
        eyebrow="AKTUELLER STATUS"
        title={n.staConnected ? n.ssid || 'WLAN verbunden' : n.apActive ? 'Hotspot-Modus' : 'Kein WLAN verbunden'}
        action={
          n.staConnected ? (
            <Badge tone="accent" dot>WLAN verbunden</Badge>
          ) : n.apActive ? (
            <Badge tone="warning" dot>Hotspot aktiv</Badge>
          ) : (
            <Badge tone="danger" dot>Offline</Badge>
          )
        }
      >
        <div className="meta-grid">
          <MetaRow label="WLAN" value={n.staConnected ? n.ssid : '—'} />
          <MetaRow label="IP-Adresse" value={n.staConnected ? n.ip : '—'} mono />
          <MetaRow
            label="Signal"
            value={
              n.staConnected ? (
                <span className="inline-flex">
                  <SignalBars rssi={n.rssi} /> {n.rssi} dBm
                </span>
              ) : (
                '—'
              )
            }
          />
          <MetaRow
            label="Hostname"
            value={
              n.staConnected ? (
                <a className="inline-link" href={`http://${hostname}.local`} target="_blank" rel="noreferrer">
                  http://{hostname}.local <ExternalLink size={12} />
                </a>
              ) : (
                `${hostname}.local`
              )
            }
          />
          <MetaRow label="Hotspot" value={n.apActive ? `Aktiv · ${n.apSsid}` : 'Inaktiv'} />
          <MetaRow label="Hotspot-IP" value={n.apIp || '192.168.4.1'} mono />
          <MetaRow
            label="Modus"
            value={n.staConnected ? 'Nur WLAN (STA)' : n.apActive ? 'Nur Hotspot (AP)' : 'Offline'}
          />
          <MetaRow label="WLAN gespeichert" value={n.stationConfigured ? 'Ja' : 'Nein'} />
        </div>
        {!n.staConnected && n.apActive && (
          <Callout tone="info" title="So erreichst du den ViewBuddy im Hotspot-Modus">
            Verbinde dein Gerät mit dem WLAN <strong>{n.apSsid}</strong> (Passwort <code>987654321</code>) und öffne{' '}
            <code>http://{n.apIp || '192.168.4.1'}</code> im Browser.
          </Callout>
        )}
      </Card>

      <div className="stack-col">
        <Card
          eyebrow="WLAN WECHSELN"
          title="Heimnetzwerk"
          subtitle="Trage das 2,4-GHz-Netzwerk ein, in dem auch deine Drucker hängen. Nach dem Speichern startet der ViewBuddy neu."
        >
          <div className="form-grid">
            <TextField
              label="Netzwerkname (SSID)"
              value={ssid}
              onChange={(e) => setSsid(e.target.value)}
              error={ssidError}
              placeholder="Name deines WLANs"
              autoComplete="off"
              spellCheck={false}
            />
            <TextField
              label="WLAN-Passwort"
              type="password"
              value={pass}
              onChange={(e) => setPass(e.target.value)}
              placeholder={w.passSet ? '•••••••• (gespeichert)' : 'Passwort eingeben'}
              autoComplete="new-password"
              hint="Nur 2,4 GHz wird unterstützt. Leer lassen, um das gespeicherte Passwort zu behalten."
            />
          </div>
          <div className="hero-actions">
            <Button icon={<Wifi size={16} />} onClick={() => void saveWifi()} loading={saving} disabled={!canSave}>
              Speichern &amp; neu starten
            </Button>
            <span className="muted small">Die Änderung wird nach einem Neustart des ViewBuddy aktiv.</span>
          </div>
          {!n.staConnected && n.apActive && (
            <Callout tone="info" title="Tipp im Hotspot-Modus">
              Trage zuerst auf der{' '}
              <a className="inline-link" href="#/printer">
                Drucker-Seite <ExternalLink size={12} />
              </a>{' '}
              deine Drucker ein. Nach dem Speichern des WLANs startet der ViewBuddy neu und wechselt ins Heimnetz.
            </Callout>
          )}
          <Callout tone="info" title="Neue Adresse nach dem Neustart">
            Wenn sich der ViewBuddy mit einem anderen WLAN verbindet, kann sich ihre IP-Adresse ändern. Danach erreichst du sie unter{' '}
            <code>http://{hostname}.local</code> oder der im Router angezeigten IP-Adresse.
          </Callout>
        </Card>

        <Card
          eyebrow="HOTSPOT"
          title="Einrichtung ohne WLAN"
          subtitle="Beim ersten Start ohne gespeicherte WLAN-Daten öffnet der ViewBuddy einen eigenen Access Point."
          action={<Badge tone={n.apActive ? 'accent' : 'neutral'} dot>{n.apActive ? 'Aktiv' : 'Inaktiv'}</Badge>}
        >
          <div className="meta-grid">
            <MetaRow label="Hotspot-Name (SSID)" value={n.apSsid || 'BambuTagger-ViewBuddy'} mono />
            <MetaRow label="Verschlüsselung" value="Offen (kein Passwort)" />
            <MetaRow label="Adresse" value="http://192.168.4.1" mono />
            <MetaRow label="Verhalten" value="Nur aktiv, wenn keine WLAN-Daten gespeichert sind" />
            <MetaRow label="Hostname" value={`${hostname}.local`} mono />
            <MetaRow label="Weboberfläche" value="Port 80 (HTTP)" />
          </div>
          <div className="ap-preview">
            <Router size={16} />
            <span>
              Hotspot: <strong>{n.apSsid || 'BambuTagger-ViewBuddy'}</strong> · ohne Passwort · IP <code>192.168.4.1</code> ·{' '}
              {n.apActive ? 'aktuell aktiv' : 'wird bei der Ersteinrichtung automatisch aktiviert'}
            </span>
          </div>
          <Callout tone="info" title="Hotspot wieder erreichen">
            Falls die gespeicherten WLAN-Daten nicht mehr passen, setze den ViewBuddy auf der{' '}
            <a className="inline-link" href="#/firmware">
              Firmware-Seite <ExternalLink size={12} />
            </a>{' '}
            zurück. Danach startet sie wieder im Hotspot-Modus mit der Adresse <code>192.168.4.1</code>.
          </Callout>
          <div className="inline-flex gap-sm muted small">
            <WifiOff size={14} /> Tipp: Bei Gastnetzwerken muss die Geräte-Kommunikation erlaubt sein, damit der ViewBuddy deine Drucker erreicht.
          </div>
        </Card>
      </div>

      <Card eyebrow="NETZWERK-HINWEIS" title="Lokale Verbindung" subtitle="Alles bleibt in deinem Heimnetz.">
        <div className="help-grid">
          <div className="help-item">
            <span className="help-icon"><Globe size={16} /></span>
            <div>
              <strong>mDNS &amp; Hostname</strong>
              <span className="muted small">Im Heimnetz erreichst du den ViewBuddy unter <code>http://{hostname}.local</code>. Die IP-Adresse wird per DHCP vergeben.</span>
            </div>
          </div>
          <div className="help-item">
            <span className="help-icon"><Wifi size={16} /></span>
            <div>
              <strong>Nur 2,4 GHz</strong>
              <span className="muted small">Der ESP32-S3 unterstützt ausschließlich das 2,4-GHz-Band. Verwende nach Möglichkeit dasselbe Netzwerk wie deine Drucker.</span>
            </div>
          </div>
          <div className="help-item">
            <span className="help-icon"><Router size={16} /></span>
            <div>
              <strong>Feste Adresse empfohlen</strong>
              <span className="muted small">Für den dauerhaften Zugriff kannst du im Router eine feste IP für den ViewBuddy reservieren.</span>
            </div>
          </div>
        </div>
      </Card>
    </>
  );
}

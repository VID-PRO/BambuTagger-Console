import { useEffect, useState } from 'react';
import { ArrowRight, KeyRound, Printer, RotateCcw, Save, Server, ShieldCheck } from 'lucide-react';
import { PageHeader, PageLoading } from '../components/PageHeader';
import { Badge, Button, Callout, Card, Segmented, TextField } from '../components/ui';
import { stateLabelDe, stateTone } from '../lib/format';
import { useViewBuddy } from '../lib/store';
import { MAX_PRINTERS } from '../lib/types';

const HOST_RE = /^[A-Za-z0-9][A-Za-z0-9.-]{0,62}$/;
const SERIAL_RE = /^[A-Za-z0-9]{3,31}$/;

function validPrinterHost(raw: string): boolean {
  const host = raw.trim();
  if (!host) return false;
  const ipv4 = /^\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3}$/.test(host);
  if (ipv4) return host.split('.').every((p) => Number(p) >= 0 && Number(p) <= 255);
  if (/^[\d.]+$/.test(host)) return false;
  return HOST_RE.test(host);
}

interface PrinterForm {
  ip: string;
  serial: string;
  accessCode: string;
  accessCodeSet: boolean;
  previewIp: string;
}

function emptyForms(): PrinterForm[] {
  return Array.from({ length: MAX_PRINTERS }, () => ({
    ip: '',
    serial: '',
    accessCode: '',
    accessCodeSet: false,
    previewIp: '',
  }));
}

export function PrinterPage() {
  const k = useViewBuddy();
  const s = k.status;
  const cfg = k.config;

  const [count, setCount] = useState(1);
  const [forms, setForms] = useState<PrinterForm[]>(emptyForms);
  const [touched, setTouched] = useState(false);
  const [saving, setSaving] = useState(false);

  useEffect(() => {
    if (!cfg) return;
    setCount(Math.max(1, Math.min(MAX_PRINTERS, cfg.printerCount || 1)));
    setForms(
      Array.from({ length: MAX_PRINTERS }, (_, i) => {
        const p = cfg.printers[i];
        return {
          ip: p?.ip ?? '',
          serial: p?.serial ?? '',
          accessCode: '',
          accessCodeSet: p?.accessCodeSet ?? false,
          previewIp: p?.previewIp ?? '',
        };
      }),
    );
    setTouched(false);
  }, [cfg]);

  if (!s || !cfg) return <PageLoading />;

  const printers = s.printers;
  const configured = cfg.printerCount;

  const ipError = (idx: number) => {
    if (!touched) return undefined;
    const value = forms[idx]?.ip ?? '';
    if (!value.trim()) return 'Bitte IP-Adresse oder Hostname angeben.';
    if (!validPrinterHost(value)) return 'Ungültige Adresse: IPv4 (z. B. 192.168.1.50) oder Hostname (z. B. drucker.local).';
    return undefined;
  };

  const serialError = (idx: number) => {
    if (!touched) return undefined;
    const value = forms[idx]?.serial ?? '';
    if (!value.trim()) return 'Bitte die Seriennummer des Druckers angeben.';
    if (!SERIAL_RE.test(value.trim())) return '3–31 Zeichen, nur Buchstaben und Ziffern.';
    return undefined;
  };

  const previewError = (idx: number) => {
    if (!touched) return undefined;
    const value = (forms[idx]?.previewIp ?? '').trim();
    if (!value) return undefined;
    if (!validPrinterHost(value)) return 'Ungültige Adresse: IPv4 oder Hostname (oder leer lassen).';
    return undefined;
  };

  const activeForms = forms.slice(0, count);
  const formValid = activeForms.every(
    (f) =>
      validPrinterHost(f.ip) &&
      SERIAL_RE.test(f.serial.trim()) &&
      f.accessCode.trim().length <= 64 &&
      (!f.previewIp.trim() || validPrinterHost(f.previewIp)),
  );
  const canSave = Boolean(formValid && !saving);

  const updateForm = (idx: number, patch: Partial<PrinterForm>) => {
    setForms((prev) => prev.map((f, i) => (i === idx ? { ...f, ...patch } : f)));
  };

  const save = async () => {
    setTouched(true);
    if (!formValid || saving) return;
    setSaving(true);
    try {
      await k.updatePrinters({
        count,
        printers: activeForms.map((f) => {
          const entry: { ip: string; serial: string; accessCode?: string; previewIp?: string } = {
            ip: f.ip.trim(),
            serial: f.serial.trim().toUpperCase(),
            previewIp: f.previewIp.trim(),
          };
          if (f.accessCode.trim()) entry.accessCode = f.accessCode.trim();
          return entry;
        }),
      });
    } catch {
      /* toast shown by store */
    } finally {
      setSaving(false);
    }
  };

  const resetForm = () => {
    setCount(Math.max(1, Math.min(MAX_PRINTERS, cfg.printerCount || 1)));
    setForms(
      Array.from({ length: MAX_PRINTERS }, (_, i) => {
        const p = cfg.printers[i];
        return {
          ip: p?.ip ?? '',
          serial: p?.serial ?? '',
          accessCode: '',
          accessCodeSet: p?.accessCodeSet ?? false,
          previewIp: p?.previewIp ?? '',
        };
      }),
    );
    setTouched(false);
  };

  return (
    <>
      <PageHeader
        eyebrow="DRUCKER · BIS ZU 4 GERÄTE"
        title={
          <>
            Deine Drucker. <span className="accent">Zentral verwaltet.</span>
          </>
        }
        lead="Der ViewBuddy verbindet sich per MQTT mit deinen Bambu-Lab-Druckern und zeigt Fortschritt, Temperaturen und Vorschau in Echtzeit – auf dem Display und im Browser."
      />

      <Card
        eyebrow="AKTUELLER STATUS"
        title={configured > 0 ? `${configured} ${configured === 1 ? 'Drucker' : 'Drucker'} konfiguriert` : 'Noch kein Drucker eingerichtet'}
        action={
          configured > 0 ? (
            <Badge tone="accent" dot>{configured} / {MAX_PRINTERS} aktiv</Badge>
          ) : (
            <Badge tone="muted" dot>Nicht eingerichtet</Badge>
          )
        }
      >
        {printers.length > 0 ? (
          <div className="console-status-list">
            {printers.map((p) => (
              <div key={p.idx} className="console-status-row">
                <span className="console-status-icon"><Printer size={16} /></span>
                <span className="console-status-copy">
                  <strong>{p.name || `Drucker ${p.idx + 1}`}</strong>
                  <span className="muted small">{p.job_name || stateLabelDe(p.state)}</span>
                </span>
                <Badge tone={stateTone(p.state)} dot>{stateLabelDe(p.state)}</Badge>
              </div>
            ))}
          </div>
        ) : (
          <p className="card-text muted">Sobald der ViewBuddy neu gestartet ist, erscheinen hier die verbundenen Drucker.</p>
        )}
        {printers.length > 0 && (
          <div className="hero-actions">
            <a className="btn btn-ghost btn-md" href="#/">
              <span>Zur Live-Übersicht</span>
              <ArrowRight size={15} />
            </a>
          </div>
        )}
      </Card>

      <Card
        eyebrow="KONFIGURATION"
        title="Druckerdaten"
        subtitle="Trage die LAN-Daten deiner Bambu-Lab-Drucker ein. Die Zugangscodes werden nur lokal auf dem ViewBuddy gespeichert und nie im Klartext an den Browser zurückgegeben."
      >
        <div className="console-count-row">
          <div>
            <span className="field-label">Anzahl konfigurierter Drucker</span>
            <span className="field-hint">Du kannst zwischen einem und vier Druckern verwalten.</span>
          </div>
          <Segmented
            options={Array.from({ length: MAX_PRINTERS }, (_, i) => ({
              value: i + 1,
              label: `${i + 1} ${i === 0 ? 'Drucker' : 'Drucker'}`,
            }))}
            value={count}
            onChange={(v) => setCount(v)}
          />
        </div>

        <div className="printer-config-stack">
          {Array.from({ length: count }, (_, idx) => (
            <section key={idx} className="printer-config-section" aria-label={`Drucker ${idx + 1}`}>
              <header className="printer-config-head">
                <div className="inline-flex gap-sm">
                  <span className="printer-config-num">{idx + 1}</span>
                  <strong>Drucker {idx + 1}</strong>
                </div>
                <span className="muted small">
                  {forms[idx]?.ip || forms[idx]?.serial ? 'Konfiguriert' : 'Noch leer'}
                </span>
              </header>
              <div className="form-grid-3">
                <TextField
                  label="IP-Adresse oder Hostname"
                  placeholder={`z. B. 192.168.1.${50 + idx}`}
                  value={forms[idx]?.ip ?? ''}
                  onChange={(e) => updateForm(idx, { ip: e.target.value })}
                  error={ipError(idx)}
                  autoComplete="off"
                  spellCheck={false}
                />
                <TextField
                  label="Seriennummer (SN)"
                  placeholder="z. B. 01P00A123456789"
                  value={forms[idx]?.serial ?? ''}
                  onChange={(e) => updateForm(idx, { serial: e.target.value.toUpperCase() })}
                  error={serialError(idx)}
                  autoComplete="off"
                  spellCheck={false}
                  className="mono-input"
                />
                <TextField
                  label="Vorschau-/Kamera-IP (optional)"
                  placeholder="leer = IP wie oben"
                  value={forms[idx]?.previewIp ?? ''}
                  onChange={(e) => updateForm(idx, { previewIp: e.target.value })}
                  error={previewError(idx)}
                  hint="Nur bei Proxy/Gateway nötig: direkte IP des Druckers für Thumbnail (FTPS 990) und Kamera (Port 6000)."
                  autoComplete="off"
                  spellCheck={false}
                />
                <TextField
                  label="Zugangscode"
                  type="password"
                  placeholder={forms[idx]?.accessCodeSet ? '•••••••• (gespeichert)' : '8-stelliger Zugangscode'}
                  value={forms[idx]?.accessCode ?? ''}
                  onChange={(e) => updateForm(idx, { accessCode: e.target.value })}
                  autoComplete="new-password"
                  hint="Leer lassen, um den gespeicherten Code nicht zu ändern."
                />
              </div>
            </section>
          ))}
        </div>

        <div className="hero-actions">
          <Button icon={<Save size={16} />} onClick={() => void save()} loading={saving} disabled={!canSave}>
            Speichern &amp; neu starten
          </Button>
          <Button variant="ghost" icon={<RotateCcw size={15} />} onClick={resetForm} disabled={saving}>
            Zurücksetzen
          </Button>
          <span className="muted small">Änderungen werden nach einem Neustart des ViewBuddy aktiv.</span>
        </div>

        <Callout tone="info" title="Nach dem Speichern">
          Der ViewBuddy startet neu und verbindet sich mit allen aktiven Druckern. Bis die erste Statusmeldung eintrifft, kann es einige Sekunden dauern.
        </Callout>

        <div className="help-grid">
          <div className="help-item">
            <span className="help-icon"><KeyRound size={16} /></span>
            <div>
              <strong>Wo finde ich den Zugangscode?</strong>
              <span className="muted small">Drucker: Einstellungen → Netzwerk → Zugangscode (8 Ziffern). Der LAN-Only-Modus muss aktiviert sein.</span>
            </div>
          </div>
          <div className="help-item">
            <span className="help-icon"><ShieldCheck size={16} /></span>
            <div>
              <strong>Bleibt alles im LAN?</strong>
              <span className="muted small">Ja. Der ViewBuddy spricht ausschließlich mit deinen Druckern im lokalen Netzwerk – keine Cloud-Anmeldung nötig.</span>
            </div>
          </div>
          <div className="help-item">
            <span className="help-icon"><Server size={16} /></span>
            <div>
              <strong>Seriennummer finden</strong>
              <span className="muted small">Drucker: Einstellungen → Allgemein → Geräteinfo oder auf dem Typenschild an der Rückseite.</span>
            </div>
          </div>
        </div>
      </Card>
    </>
  );
}

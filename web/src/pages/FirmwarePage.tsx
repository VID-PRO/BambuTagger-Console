import { useCallback, useEffect, useState } from 'react';
import {
  CloudDownload,
  Cpu,
  FileUp,
  HardDrive,
  Monitor,
  RefreshCw,
  RotateCcw,
  ShieldAlert,
  ShieldCheck,
} from 'lucide-react';
import { PageHeader, PageLoading } from '../components/PageHeader';
import { Badge, Button, Callout, Card, MetaRow, Modal, ProgressBar, TextField } from '../components/ui';
import { formatBytes, formatUptime } from '../lib/format';
import { useViewBuddy } from '../lib/store';
import type { ReleaseInfo } from '../lib/types';

const sleep = (ms: number) => new Promise<void>((r) => window.setTimeout(r, ms));

type GhPhase = 'idle' | 'checking' | 'starting' | 'installing' | 'done' | 'error';
type UpPhase = 'idle' | 'uploading' | 'installing' | 'done' | 'error';

export function FirmwarePage() {
  const k = useViewBuddy();
  const s = k.status;

  const [release, setRelease] = useState<ReleaseInfo | null>(null);
  const [ghPhase, setGhPhase] = useState<GhPhase>('idle');
  const [ghError, setGhError] = useState<string | null>(null);
  const [upFile, setUpFile] = useState<File | null>(null);
  const [upPhase, setUpPhase] = useState<UpPhase>('idle');
  const [upPct, setUpPct] = useState(0);
  const [upError, setUpError] = useState<string | null>(null);
  const [upDoneSize, setUpDoneSize] = useState<number | null>(null);

  const [rebootOpen, setRebootOpen] = useState(false);
  const [resetOpen, setResetOpen] = useState(false);
  const [resetText, setResetText] = useState('');
  const [resetting, setResetting] = useState(false);

  const checkRelease = useCallback(
    async (silent = false) => {
      if (!silent) setGhError(null);
      setGhPhase((p) => (p === 'installing' || p === 'starting' ? p : 'checking'));
      try {
        const r = await k.checkRelease();
        setRelease(r);
        setGhError(null);
        setGhPhase((p) => (p === 'installing' || p === 'starting' ? p : 'idle'));
      } catch (e) {
        setGhError(e instanceof Error ? e.message : String(e));
        setGhPhase((p) => (p === 'installing' || p === 'starting' ? p : 'error'));
      }
    },
    [k],
  );

  useEffect(() => {
    void checkRelease(true);
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  if (!s) return <PageLoading />;
  const m = s.meta;
  const heapUsed = m.heapTotal - m.heapFree;
  const psramUsed = m.psramTotal - m.psramFree;
  const busyGh = ghPhase === 'starting' || ghPhase === 'installing';
  const busyUp = upPhase === 'uploading' || upPhase === 'installing';
  const busy = busyGh || busyUp;

  const waitForDevice = async (minWaitMs: number): Promise<void> => {
    const backend = k.backend;
    if (!backend) throw new Error('Backend nicht bereit');
    const t0 = Date.now();
    let sawOffline = false;
    await sleep(1200);
    while (Date.now() - t0 < 120000) {
      try {
        const st = await backend.getStatus();
        if (st.ota.error) throw new Error(st.ota.error);
        if (sawOffline || k.mode === 'demo' || Date.now() - t0 > minWaitMs) break;
      } catch (e) {
        if (k.mode === 'demo') throw e;
        sawOffline = true;
      }
      await sleep(800);
    }
    if (Date.now() - t0 >= 120000) {
      throw new Error('Der ViewBuddy hat sich nach dem Update nicht wieder gemeldet. Bitte Strom prüfen und die Seite neu laden.');
    }
    await k.refresh();
  };

  const installFromGithub = async () => {
    setGhError(null);
    setGhPhase('starting');
    try {
      await k.updateFromGithub();
      setGhPhase('installing');
      await waitForDevice(k.mode === 'demo' ? 1600 : 6500);
      setGhPhase('done');
      setRelease((r) => (r ? { ...r, update: false } : r));
      k.toast('Firmware-Update von GitHub erfolgreich abgeschlossen', 'ok');
    } catch (e) {
      setGhError(e instanceof Error ? e.message : String(e));
      setGhPhase('error');
      void k.refresh();
    }
  };

  const installFromFile = async () => {
    if (!upFile || busyUp) return;
    if (!/\.bin$/i.test(upFile.name)) {
      setUpError('Bitte eine Firmware-Datei mit der Endung .bin auswählen.');
      setUpPhase('error');
      return;
    }
    setUpError(null);
    setUpDoneSize(null);
    setUpPct(0);
    setUpPhase('uploading');
    try {
      const res = await k.uploadFirmware(upFile, (p) => setUpPct(p));
      setUpPct(100);
      setUpPhase('installing');
      await waitForDevice(k.mode === 'demo' ? 1600 : 6500);
      setUpDoneSize(res.size ?? upFile.size);
      setUpPhase('done');
      k.toast('Firmware-Update per Upload erfolgreich abgeschlossen', 'ok');
    } catch (e) {
      setUpError(e instanceof Error ? e.message : String(e));
      setUpPhase('error');
      void k.refresh();
    }
  };

  const doReset = async () => {
    if (resetText.trim().toUpperCase() !== 'RESET') return;
    setResetting(true);
    try {
      await k.factoryReset();
      setResetOpen(false);
      setResetText('');
    } finally {
      setResetting(false);
    }
  };

  const ghStatusText =
    ghPhase === 'starting'
      ? 'Verbindung zu GitHub wird aufgebaut …'
      : ghPhase === 'installing'
        ? 'Update wird geladen und geschrieben, ViewBuddy startet neu …'
        : '';

  return (
    <>
      <PageHeader
        eyebrow="FIRMWARE · OTA & DIAGNOSE"
        title={
          <>
            Aktuell bleiben. <span className="accent">Ohne USB-Kabel.</span>
          </>
        }
        lead="Aktualisiere die Firmware direkt aus GitHub, prüfe Speicher und Laufzeit oder starte den ViewBuddy neu. Deine Einstellungen bleiben dabei erhalten."
      />

      <div className="two-col">
        <Card eyebrow="SYSTEM" title="Gerät & Version" action={<Badge tone="accent">v{m.version}</Badge>}>
          <div className="meta-grid">
            <MetaRow label="Firmware" value={`BambuTagger-ViewBuddy ${m.version}`} />
            <MetaRow label="Build" value={m.build} mono />
            <MetaRow label="Prozessor" value={m.chip} />
            <MetaRow label="MAC-Adresse" value={m.mac} mono />
            <MetaRow label="Laufzeit" value={formatUptime(m.uptimeSec)} />
            <MetaRow label="Hostname" value={`${s.network.hostname}.local`} />
            <MetaRow label="Web-Build" value={m.webBuild || '—'} mono />
          </div>
        </Card>

        <Card eyebrow="RESSOURCEN" title="Speicher">
          <div className="res-list">
            <div className="res-row">
              <div className="res-head">
                <span><Cpu size={14} /> Interner RAM</span>
                <span className="mono small">{formatBytes(heapUsed)} / {formatBytes(m.heapTotal)}</span>
              </div>
              <ProgressBar value={heapUsed} max={m.heapTotal} tone={heapUsed / m.heapTotal > 0.85 ? 'warning' : 'accent'} />
            </div>
            <div className="res-row">
              <div className="res-head">
                <span><HardDrive size={14} /> PSRAM</span>
                <span className="mono small">{formatBytes(psramUsed)} / {formatBytes(m.psramTotal)}</span>
              </div>
              <ProgressBar value={psramUsed} max={m.psramTotal} tone={psramUsed / m.psramTotal > 0.85 ? 'warning' : 'accent'} />
            </div>
            <div className="res-row">
              <div className="res-head">
                <span><FileUp size={14} /> App-Partition</span>
                <span className="mono small">{formatBytes(m.flashUsed)} / {formatBytes(m.flashTotal)}</span>
              </div>
              <ProgressBar value={m.flashUsed} max={m.flashTotal} tone="accent" />
            </div>
          </div>
        </Card>
      </div>

      <Card
        eyebrow="GITHUB-RELEASE"
        title="Ein-Klick-Update"
        subtitle="Prüft das neueste Release auf GitHub und installiert die Firmware direkt auf dem ViewBuddy."
        action={
          <Button
            variant="outline"
            size="sm"
            icon={<RefreshCw size={14} />}
            onClick={() => void checkRelease()}
            loading={ghPhase === 'checking'}
            disabled={busy}
          >
            Erneut prüfen
          </Button>
        }
      >
        <div className="rel-row">
          <div className="rel-versions">
            <div className="rel-version">
              <span className="field-label">Installiert</span>
              <strong>v{m.version}</strong>
            </div>
            <div className="rel-version">
              <span className="field-label">Neuestes Release</span>
              <strong className="tone-text-accent">
                {release ? release.tag : ghPhase === 'checking' ? 'Prüfe …' : '—'}
              </strong>
            </div>
            {release && ghPhase !== 'checking' && (
              <Badge tone={release.update ? 'warning' : 'accent'} dot>
                {release.update ? 'Update verfügbar' : 'Aktuell'}
              </Badge>
            )}
          </div>
          {ghStatusText && (
            <div className="ota-progress">
              <div className="slider-head">
                <span className="field-label">{ghStatusText}</span>
                <span className="slider-value">Bitte warten</span>
              </div>
              <ProgressBar value={100} tone="accent" />
            </div>
          )}
          {ghError && (
            <Callout
              tone={ghPhase === 'error' ? 'danger' : 'warning'}
              title={ghPhase === 'error' && release ? 'Update fehlgeschlagen' : 'Release-Prüfung nicht möglich'}
            >
              {ghError}
            </Callout>
          )}
          {ghError && ghPhase === 'error' && !release && (
            <Callout tone="warning" title="Kein GitHub-Zugriff">
              Prüfe die WLAN-Verbindung des ViewBuddy und versuche es erneut. Die Firmware-Prüfung benötigt eine Internetverbindung.
            </Callout>
          )}
          {ghPhase === 'done' && (
            <Callout tone="success" title="Update abgeschlossen">
              Der ViewBuddy läuft mit der neuen Firmware. Deine Einstellungen bleiben erhalten.
            </Callout>
          )}
        </div>
        <div className="hero-actions">
          <Button
            icon={<CloudDownload size={16} />}
            onClick={() => void installFromGithub()}
            loading={busy}
            disabled={busy || !release || !release.update}
          >
            {busy
              ? 'Update läuft …'
              : release?.update
                ? `Version ${release.tag} installieren`
                : 'Kein Update verfügbar'}
          </Button>
          <span className="muted small">Nur mit verbundenem WLAN möglich. Ein Downgrade ist nicht vorgesehen.</span>
        </div>
        <div className="callout callout-info">
          <span className="callout-icon"><ShieldAlert size={16} /></span>
          <div className="callout-body">
            <div className="callout-text">
              Das Update wird von GitHub (<code>VID-PRO/BambuTagger-ViewBuddy</code>) geladen, geprüft und in die freie OTA-Partition geschrieben. Der ViewBuddy startet danach automatisch neu.
            </div>
          </div>
        </div>
      </Card>

      <Card
        eyebrow="LOKALE FIRMWARE"
        title="Firmware-Datei hochladen"
        subtitle="Spielt eine gebaute firmware.bin direkt über WLAN ein – ohne GitHub und ohne USB-Kabel."
      >
        <div className="ota-file-row">
          <input
            className="ota-file-input"
            type="file"
            accept=".bin,application/octet-stream"
            disabled={busy}
            onChange={(e) => {
              setUpFile(e.target.files?.[0] ?? null);
              setUpError(null);
              setUpDoneSize(null);
              if (upPhase === 'done' || upPhase === 'error') {
                setUpPhase('idle');
                setUpPct(0);
              }
            }}
          />
          <Button
            icon={<FileUp size={16} />}
            onClick={() => void installFromFile()}
            loading={busyUp}
            disabled={busy || !upFile}
          >
            {busyUp ? (upPhase === 'uploading' ? `Upload läuft … ${upPct}%` : 'Update läuft …') : 'Firmware hochladen'}
          </Button>
        </div>
        {(upPhase === 'uploading' || upPhase === 'installing') && (
          <div className="ota-progress">
            <div className="slider-head">
              <span className="field-label">
                {upPhase === 'uploading'
                  ? `Firmware wird übertragen … ${upPct}%`
                  : 'Firmware wird geschrieben, ViewBuddy startet neu …'}
              </span>
              <span className="slider-value">{upPct}%</span>
            </div>
            <ProgressBar value={upPct} tone="accent" />
          </div>
        )}
        {upError && (
          <Callout tone="danger" title="Update fehlgeschlagen">{upError}</Callout>
        )}
        {upPhase === 'done' && (
          <Callout tone="success" title="Update abgeschlossen">
            Die Firmware{upDoneSize ? ` (${formatBytes(upDoneSize)})` : ''} wurde geschrieben und der ViewBuddy ist neu gestartet. Deine Einstellungen bleiben erhalten.
          </Callout>
        )}
        <div className="callout callout-info" style={{ marginTop: 14 }}>
          <span className="callout-icon"><ShieldCheck size={16} /></span>
          <div className="callout-body">
            <div className="callout-text">
              Die Datei wird per <code>POST /api/update/upload</code> an der ViewBuddy übertragen und in die freie OTA-Partition geschrieben. Der Fortschritt erscheint auch auf dem Touchdisplay.
            </div>
          </div>
        </div>
      </Card>

      <div className="two-col">
        <Card eyebrow="NEUSTART" title="Gerät neu starten" subtitle="Beendet alle Verbindungen und startet der ViewBuddy neu. Einstellungen bleiben erhalten.">
          <div className="danger-actions">
            <Button variant="outline" icon={<RotateCcw size={16} />} onClick={() => setRebootOpen(true)}>
              Neustart
            </Button>
            <Button variant="danger-ghost" icon={<ShieldAlert size={16} />} onClick={() => setResetOpen(true)}>
              Werkseinstellungen
            </Button>
          </div>
          <p className="field-hint">
            Ein Werksreset löscht WLAN- und Druckerdaten. Danach startet der ViewBuddy im Hotspot-Modus mit der Adresse <code>192.168.4.1</code>.
          </p>
        </Card>

        <Card eyebrow="GUT ZU WISSEN" title="Sicheres Update" subtitle="Beide Update-Wege nutzen dieselbe Firmware aus dem GitHub-Release.">
          <div className="help-grid">
            <div className="help-item">
              <span className="help-icon"><Monitor size={16} /></span>
              <div>
                <strong>Auch am Touchdisplay</strong>
                <span className="muted small">Auf dem Display des ViewBuddy lässt sich das Firmware-Update ebenfalls über Einstellungen → Firmware-Upgrade starten.</span>
              </div>
            </div>
            <div className="help-item">
              <span className="help-icon"><ShieldCheck size={16} /></span>
              <div>
                <strong>Einstellungen bleiben</strong>
                <span className="muted small">WLAN- und Druckerdaten liegen im NVS und bleiben bei einem Firmware-Update erhalten.</span>
              </div>
            </div>
            <div className="help-item">
              <span className="help-icon"><CloudDownload size={16} /></span>
              <div>
                <strong>Neustart inklusive</strong>
                <span className="muted small">Nach dem Schreiben startet der ViewBuddy automatisch neu. Die Weboberfläche verbindet sich danach wieder selbstständig.</span>
              </div>
            </div>
          </div>
        </Card>
      </div>

      <Modal
        open={rebootOpen}
        title="ViewBuddy neu starten?"
        onClose={() => setRebootOpen(false)}
        footer={
          <>
            <Button variant="ghost" onClick={() => setRebootOpen(false)}>
              Abbrechen
            </Button>
            <Button
              icon={<RotateCcw size={16} />}
              onClick={() => {
                setRebootOpen(false);
                void k.reboot();
              }}
            >
              Jetzt neu starten
            </Button>
          </>
        }
      >
        <p>Der ViewBuddy ist für einige Sekunden nicht erreichbar. Die Weboberfläche verbindet sich danach automatisch wieder.</p>
      </Modal>

      <Modal
        open={resetOpen}
        title="Auf Werkseinstellungen zurücksetzen?"
        onClose={() => {
          setResetOpen(false);
          setResetText('');
        }}
        footer={
          <>
            <Button
              variant="ghost"
              onClick={() => {
                setResetOpen(false);
                setResetText('');
              }}
            >
              Abbrechen
            </Button>
            <Button
              variant="danger"
              icon={<ShieldAlert size={16} />}
              disabled={resetText.trim().toUpperCase() !== 'RESET'}
              loading={resetting}
              onClick={() => void doReset()}
            >
              Alles löschen &amp; zurücksetzen
            </Button>
          </>
        }
      >
        <p>
          Dabei werden <strong>WLAN-Zugang und Druckerdaten</strong> unwiderruflich gelöscht. Der ViewBuddy startet anschließend im Hotspot-Modus mit dem Hotspot <code>BambuTagger-ViewBuddy</code> (Passwort <code>987654321</code>) und der Adresse <code>192.168.4.1</code>.
        </p>
        <TextField
          label="Zur Bestätigung RESET eingeben"
          placeholder="RESET"
          value={resetText}
          onChange={(e) => setResetText(e.target.value)}
          autoComplete="off"
          spellCheck={false}
        />
      </Modal>
    </>
  );
}

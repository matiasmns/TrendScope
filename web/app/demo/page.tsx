import { getStore } from "@/lib/store";
import { summarize, MIN_PASSES_TO_COMPARE, type AdStats } from "@/lib/stats";
import { DEFAULT_PLAYLIST, adName } from "@/lib/playlist";

export const dynamic = "force-dynamic";

const pct = (r: number | null) => (r === null ? "—" : `${Math.round(r * 100)}%`);
const secs = (ms: number) => (ms ? `${Math.round(ms / 1000)} s` : "—");

function ago(iso: string | null): string {
  if (!iso) return "todavía no llegaron datos";
  const m = Math.round((Date.now() - new Date(iso).getTime()) / 60000);
  if (m < 1) return "último dato: hace menos de un minuto";
  if (m < 60) return `último dato: hace ${m} min`;
  const h = Math.round(m / 60);
  return h < 48 ? `último dato: hace ${h} h` : `último dato: hace ${Math.round(h / 24)} días`;
}

function Bar({ label, value, num, den }: { label: string; value: number | null; num: number; den: number }) {
  return (
    <div className="bar">
      <span>{label}</span>
      <div className="track"><div className="fill" style={{ width: `${Math.round((value ?? 0) * 100)}%` }} /></div>
      <b>{pct(value)}</b>
      <small>{num} de {den}</small>
    </div>
  );
}

function AdCard({ s, isWinner }: { s: AdStats; isWinner: boolean }) {
  const ad = DEFAULT_PLAYLIST.ads.find((a) => a.key === s.key);
  const votes = s.likes + s.dislikes;
  return (
    <article className={`card ad ${isWinner ? "win" : ""}`}>
      {ad?.image ? <div className="thumb" style={{ backgroundImage: `url(${ad.image})` }} /> : <div className="thumb empty">{s.key}</div>}
      <div className="adhead">
        <span className="key">{s.key}</span>
        <div>
          <h3>{ad?.headline ?? s.key}</h3>
          <p className="muted">{ad?.offer.title}</p>
        </div>
        {isWinner && <span className="tag good">Va ganando</span>}
        {!s.enoughData && <span className="tag">Pocos datos</span>}
      </div>
      <p className="muted small">{s.passes} pasadas · se frenaron en promedio {secs(s.avgStopMs)}</p>
      <Bar label="Se frenó" value={s.stopRate} num={s.stops} den={s.passes} />
      <Bar label="Se acercó" value={s.approachRate} num={s.approaches} den={s.passes} />
      <Bar label="👍 Me interesa" value={votes ? s.likes / votes : null} num={s.likes} den={votes} />
    </article>
  );
}

export default async function Demo({ searchParams }: { searchParams: Promise<{ device?: string }> }) {
  const sp = await searchParams;
  const device = /^[a-z0-9-]{1,40}$/.test(sp.device ?? "") ? sp.device! : process.env.DEMO_DEVICE ?? "filomena-01";
  let error = "";
  let summary = summarize([]);
  try {
    const rows = await getStore().list(device, new Date(Date.now() - 7 * 86400_000).toISOString());
    summary = summarize(rows);
  } catch (e) {
    error = "No se pudieron leer los datos en este momento.";
    console.error("[demo]", e);
  }
  const w = summary.winner;

  return (
    <main>
      <meta httpEquiv="refresh" content="30" />
      <header>
        <p className="eyebrow">TrendScope Station · prueba real</p>
        <h1>¿Qué publicidad hace frenar y acercar a la gente?</h1>
        <p className="lead">
          5 publicidades de <b>La Filomena</b> (Mar del Plata) rotan en una pantalla con un sensor de distancia.
          Sin cámaras: solo distancia y tiempo. Si alguien se acerca a menos de 1,2 m, la pantalla le ofrece una promo.
        </p>
        <p className="muted small">Últimos 7 días · {ago(summary.lastEventAt)} · se actualiza solo</p>
      </header>

      {error && <div className="alert">{error}</div>}

      <section className="kpis">
        <div className="card kpi"><b>{summary.totalPasses}</b><span>personas pasaron</span></div>
        <div className="card kpi"><b>{summary.ads.reduce((n, a) => n + a.stops, 0)}</b><span>se frenaron a mirar</span></div>
        <div className="card kpi"><b>{summary.totalApproaches}</b><span>se acercaron (promo)</span></div>
        <div className="card kpi"><b>{summary.ads.reduce((n, a) => n + a.likes, 0)}</b><span>tocaron “Me interesa”</span></div>
      </section>

      <section className="card highlight">
        {w ? (
          <p>
            <b>Va ganando la {w.key}: {adName(w.key)}.</b> Se acercó el {pct(w.approachRate)} de los que pasaron,
            contra {pct(w.restRate)} del resto.
          </p>
        ) : (
          <p>
            <b>Todavía no se puede comparar.</b> Hace falta que al menos dos publicidades tengan {MIN_PASSES_TO_COMPARE} pasadas o más.
          </p>
        )}
      </section>

      <section className="grid">
        {summary.ads.map((s) => <AdCard key={s.key} s={s} isWinner={w?.key === s.key} />)}
      </section>

      <footer className="muted small">
        “Se frenó” = 3 s o más a menos de 3 m. “Se acercó” = a menos de 1,2 m (dispara la promo). Los números salen de los eventos del sensor.
        Proyecto para Merry Shipmas 2026 · <a href="https://github.com/matiasmns/TrendScope">código</a>
      </footer>
    </main>
  );
}

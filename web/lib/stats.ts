import type { EventRow } from "./schema";

export const AD_KEYS = ["A", "B", "C", "D", "E"] as const;
export const MIN_PASSES_TO_COMPARE = 10;

export type AdStats = {
  key: string;
  passes: number; // sesiones (sin personal) que empezaron con este aviso al aire
  stops: number; // de esas, se frenaron (stop o approach)
  approaches: number; // se acercaron con este aviso al aire
  offers: number; // promos mostradas
  likes: number;
  dislikes: number;
  avgStopMs: number;
  stopRate: number | null;
  approachRate: number | null;
  enoughData: boolean;
};

export type Summary = {
  totalPasses: number;
  totalApproaches: number;
  lastEventAt: string | null;
  ads: AdStats[];
  winner: { key: string; approachRate: number; restRate: number } | null;
};

const rate = (num: number, den: number) => (den > 0 ? num / den : null);

// Números siempre desde los eventos (nunca de un LLM). Reglas del embudo del design doc.
export function summarize(rows: EventRow[]): Summary {
  const by = new Map<string, AdStats & { stopMsSum: number }>();
  for (const k of AD_KEYS) {
    by.set(k, { key: k, passes: 0, stops: 0, approaches: 0, offers: 0, likes: 0, dislikes: 0,
      avgStopMs: 0, stopRate: null, approachRate: null, enoughData: false, stopMsSum: 0 });
  }
  let lastEventAt: string | null = null;
  for (const r of rows) {
    if (!lastEventAt || r.occurred_at > lastEventAt) lastEventAt = r.occurred_at;
    if (r.type === "vote") {
      const s = r.ad ? by.get(r.ad) : undefined;
      if (s) { if ((r.vote ?? 0) > 0) s.likes++; else s.dislikes++; }
      continue;
    }
    if (r.kind === "staff") continue;
    const s = r.ad ? by.get(r.ad) : undefined;
    if (s) {
      s.passes++;
      if (r.kind === "stop" || r.kind === "approach") { s.stops++; s.stopMsSum += r.duration_ms ?? 0; }
    }
    if (r.kind === "approach") {
      const a = r.approach_ad ? by.get(r.approach_ad) : undefined;
      if (a) { a.approaches++; if (r.offered) a.offers++; }
    }
  }
  const ads: AdStats[] = [...by.values()].map(({ stopMsSum, ...s }) => ({
    ...s,
    avgStopMs: s.stops ? Math.round(stopMsSum / s.stops) : 0,
    stopRate: rate(s.stops, s.passes),
    approachRate: rate(s.approaches, s.passes),
    enoughData: s.passes >= MIN_PASSES_TO_COMPARE,
  }));
  const eligible = ads.filter((a) => a.enoughData && a.approachRate !== null);
  let winner: Summary["winner"] = null;
  if (eligible.length >= 2) {
    const best = eligible.reduce((x, y) => ((y.approachRate ?? 0) > (x.approachRate ?? 0) ? y : x));
    const rest = eligible.filter((a) => a.key !== best.key);
    const restP = rest.reduce((n, a) => n + a.passes, 0);
    const restA = rest.reduce((n, a) => n + a.approaches, 0);
    winner = { key: best.key, approachRate: best.approachRate ?? 0, restRate: restP ? restA / restP : 0 };
  }
  return {
    totalPasses: ads.reduce((n, a) => n + a.passes, 0),
    totalApproaches: ads.reduce((n, a) => n + a.approaches, 0),
    lastEventAt,
    ads,
    winner,
  };
}

import { describe, expect, it } from "vitest";
import { summarize } from "@/lib/stats";
import type { EventRow } from "@/lib/schema";

let n = 0;
function s(kind: "pass" | "stop" | "approach" | "staff", ad: string, approachAd: string | null = null, offered = false): EventRow {
  return {
    device_id: "d", uid: `s${n++}`, type: "session", kind, ad, approach_ad: approachAd,
    duration_ms: 4000, min_cm: 100, offered, offer_code: offered ? "ABCD" : null, vote: null,
    occurred_at: `2026-12-12T20:00:${String(n % 60).padStart(2, "0")}.000Z`, received_at: "2026-12-12T20:01:00.000Z",
  };
}
function v(ad: string, value: 1 | -1): EventRow {
  return { device_id: "d", uid: `v${n++}`, type: "vote", kind: null, ad, approach_ad: null, duration_ms: null, min_cm: null,
    offered: null, offer_code: null, vote: value, occurred_at: "2026-12-12T20:00:00.000Z", received_at: "2026-12-12T20:01:00.000Z" };
}
const times = <T,>(k: number, f: () => T) => Array.from({ length: k }, f);

describe("summarize", () => {
  it("embudo anidado: frenadas incluyen acercamientos; el personal no cuenta", () => {
    const sum = summarize([s("pass", "A"), s("stop", "A"), s("approach", "A", "A", true), s("staff", "A")]);
    const a = sum.ads.find((x) => x.key === "A")!;
    expect(a.passes).toBe(3);
    expect(a.stops).toBe(2);
    expect(a.approaches).toBe(1);
    expect(a.offers).toBe(1);
  });

  it("el acercamiento se atribuye a la publicidad al aire cuando se acercó", () => {
    const sum = summarize([s("approach", "B", "C", true)]);
    expect(sum.ads.find((x) => x.key === "B")!.passes).toBe(1);
    expect(sum.ads.find((x) => x.key === "B")!.approaches).toBe(0);
    expect(sum.ads.find((x) => x.key === "C")!.approaches).toBe(1);
  });

  it("los votos se cuentan por publicidad", () => {
    const sum = summarize([v("D", 1), v("D", 1), v("D", -1)]);
    const d = sum.ads.find((x) => x.key === "D")!;
    expect([d.likes, d.dislikes]).toEqual([2, 1]);
  });

  it("no declara ganador con pocos datos", () => {
    const sum = summarize([...times(9, () => s("approach", "A", "A")), ...times(20, () => s("pass", "B"))]);
    expect(sum.ads.find((x) => x.key === "A")!.enoughData).toBe(false);
    expect(sum.winner).toBeNull(); // solo B tiene 10+ pasadas
  });

  it("elige ganador por % que se acercó entre las que tienen 10+ pasadas", () => {
    const rows = [
      ...times(5, () => s("approach", "A", "A")), ...times(5, () => s("pass", "A")), // A: 50%
      ...times(2, () => s("approach", "C", "C")), ...times(18, () => s("pass", "C")), // C: 10%
    ];
    const sum = summarize(rows);
    expect(sum.winner?.key).toBe("A");
    expect(sum.winner?.approachRate).toBeCloseTo(0.5);
    expect(sum.winner?.restRate).toBeCloseTo(0.1);
  });

  it("sin eventos: todo en cero y sin ganador", () => {
    const sum = summarize([]);
    expect(sum.totalPasses).toBe(0);
    expect(sum.winner).toBeNull();
    expect(sum.lastEventAt).toBeNull();
  });
});

import { NextResponse } from "next/server";
import { getStore } from "@/lib/store";
import { summarize } from "@/lib/stats";

export const dynamic = "force-dynamic";

// GET /api/insights?device=filomena-01&days=7
// Lo que leen el /demo y, en la parte B, el agente Concierge. Público y de solo lectura:
// son agregados sin datos personales (no incluye códigos de cupón).
export async function GET(req: Request) {
  const url = new URL(req.url);
  const device = url.searchParams.get("device") ?? process.env.DEMO_DEVICE ?? "filomena-01";
  const days = Math.min(30, Math.max(1, Number(url.searchParams.get("days") ?? 7) || 7));
  if (!/^[a-z0-9-]{1,40}$/.test(device)) return NextResponse.json({ ok: false }, { status: 400 });
  try {
    const since = new Date(Date.now() - days * 86400_000).toISOString();
    const rows = await getStore().list(device, since);
    return NextResponse.json({ ok: true, device, days, ...summarize(rows) });
  } catch (err) {
    console.error("[insights]", err);
    return NextResponse.json({ ok: false, error: "no disponible" }, { status: 503 });
  }
}

import { NextResponse } from "next/server";
import { DEFAULT_PLAYLIST } from "@/lib/playlist";

export const dynamic = "force-dynamic";

// GET /api/devices/{id}/playlist
// Parte B (día 17): devolverá la playlist APROBADA por el dueño desde la base.
// Hoy devuelve la de fábrica, para que el contrato con el ESP32 ya exista.
export async function GET(_req: Request, ctx: { params: Promise<{ id: string }> }) {
  const { id } = await ctx.params;
  if (!/^[a-z0-9-]{1,40}$/.test(id)) return NextResponse.json({ ok: false }, { status: 400 });
  return NextResponse.json({ device_id: id, ...DEFAULT_PLAYLIST });
}

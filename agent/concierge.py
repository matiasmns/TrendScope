"""TrendScope Concierge · agente de Fetch.ai (Chat Protocol) para ASI:One.

Para quién: el shopping y cada local que pone avisos en el tótem.
Qué contesta (en criollo, con números y su fuente):
  - "¿Qué local hizo frenar más gente?"  → ranking por tasa de acercamiento.
  - "¿Cómo le fue a Havanna?"            → embudo de ese local.
  - "¿Qué rubro funciona mejor?"         → agrupa los avisos por rubro.
  - "¿Qué promo conviene cambiar?"       → el aviso que menos acerca (con datos suficientes).
  - "Resumen de hoy / de la semana"      → totales + ganador.

Reglas (CLAUDE.md §1 y arquitectura-agentes.md §6):
  - Todos los números salen de /api/insights (SQL). Ningún LLM inventa ni redondea cifras.
  - Lenguaje honesto: "se frenó", "se acercó". Nunca "miró" ni "atención".
  - Con menos de 10 pasadas por aviso: "todavía no se puede comparar".
  - El agente no publica promos: solo informa. Las promos las aprueba el comercio.

Correr local (mailbox de Agentverse), desde trendscope-station/agent:
  py -3.12 -m venv .venv ; .\\.venv\\Scripts\\pip install -r requirements.txt
  $env:AGENT_SEED="<frase-secreta-larga>" ; .\\.venv\\Scripts\\python concierge.py
Alojado en Agentverse (sigue prendido del 21 al 23 dic sin la MSI): ver README.md.
"""

from __future__ import annotations

import json
import os
import re
import unicodedata
import urllib.request
from datetime import datetime, timezone
from uuid import uuid4

API = os.environ.get("TS_API", "https://trendscope-seven-gamma.vercel.app")
DEVICE = os.environ.get("TS_DEVICE", "filomena-01")
MIN_PASSES = 10  # igual que web/lib/stats.ts

# ---------------------------------------------------------------- datos (solo lectura)


def _get_json(url: str) -> dict:
    req = urllib.request.Request(url, headers={"User-Agent": "trendscope-concierge"})
    with urllib.request.urlopen(req, timeout=10) as r:
        return json.loads(r.read().decode("utf-8"))


def fetch(device: str, days: int) -> tuple[dict, dict]:
    insights = _get_json(f"{API}/api/insights?device={device}&days={days}")
    try:
        playlist = _get_json(f"{API}/api/devices/{device}/playlist")
    except Exception:
        playlist = {"ads": []}
    return insights, playlist


def merge(insights: dict, playlist: dict) -> list[dict]:
    """Une los números de cada aviso con su local/rubro/promo de la playlist."""
    meta = {a.get("key"): a for a in playlist.get("ads", [])}
    out = []
    for s in insights.get("ads", []):
        m = meta.get(s["key"], {})
        offer = m.get("offer") or {}
        out.append({
            **s,
            "store": m.get("store") or m.get("headline") or f"Aviso {s['key']}",
            "rubro": m.get("rubro") or "",
            "headline": m.get("headline") or "",
            "offer": offer.get("title") or m.get("offerTitle") or "",
        })
    return out


# ---------------------------------------------------------------- texto


def norm(t: str) -> str:
    t = unicodedata.normalize("NFD", t.lower())
    return "".join(c for c in t if unicodedata.category(c) != "Mn")


def pct(x: float | None) -> str:
    return "—" if x is None else f"{round(x * 100)}%"


def secs(ms: int) -> str:
    return f"{ms / 1000:.1f}".replace(".", ",") + " s"


def days_from(text: str) -> tuple[int, str]:
    t = norm(text)
    if "hoy" in t:
        return 1, "hoy"
    if "mes" in t:
        return 30, "los últimos 30 días"
    return 7, "los últimos 7 días"


def intent(text: str, ads: list[dict]) -> tuple[str, dict | None]:
    t = norm(text)
    for a in ads:  # ¿nombró un local?
        name = norm(a["store"])
        if name and len(name) >= 3 and name in t:
            return "store", a
    m = re.search(r"\baviso\s+([a-z])\b", t)
    if m:
        hit = next((a for a in ads if a["key"].lower() == m.group(1)), None)
        if hit:
            return "store", hit
    if "rubro" in t or "categoria" in t or "tipo de local" in t:
        return "rubro", None
    if any(w in t for w in ("cambiar", "peor", "flojo", "no anda", "no funciona", "mejorar")):
        return "worst", None
    if any(w in t for w in ("mejor", "gano", "ganador", "funciono", "funciona", "ranking", "mas gente")):
        return "ranking", None
    if any(w in t for w in ("resumen", "como va", "como vamos", "datos", "numeros", "hoy", "semana")):
        return "summary", None
    return "help", None


HELP = (
    "Soy el Concierge de TrendScope Station: un tótem con sensor de distancia (sin cámara) "
    "que mide qué avisos hacen frenar y acercar a la gente en un shopping.\n\n"
    "Podés preguntarme:\n"
    "• ¿Qué local hizo frenar más gente esta semana?\n"
    "• ¿Cómo le fue a <nombre del local>?\n"
    "• ¿Qué rubro funciona mejor?\n"
    "• ¿Qué promo conviene cambiar?\n"
    "• Resumen de hoy"
)


def no_data(period: str, insights: dict) -> str:
    return (
        f"Todavía no hay pasadas registradas en {period} en el tótem «{insights.get('device')}». "
        "Cuando la estación esté encendida y pase gente, te digo qué local la hace frenar."
    )


def line(a: dict) -> str:
    rubro = f" ({a['rubro']})" if a["rubro"] else ""
    return (f"{a['store']}{rubro}: se acercó el {pct(a['approachRate'])} "
            f"({a['approaches']} de {a['passes']} pasadas), se frenó el {pct(a['stopRate'])}")


def answer(text: str, insights: dict, playlist: dict) -> str:
    ads = merge(insights, playlist)
    kind, hit = intent(text, ads)
    if kind == "help":
        return HELP
    _, period = days_from(text)
    src = f"\n\nFuente: {insights.get('totalPasses', 0)} pasadas medidas en {period}. Panel: {API}/demo"
    if not insights.get("totalPasses"):
        return no_data(period, insights)

    ok = [a for a in ads if a["enoughData"] and a["approachRate"] is not None]
    few = [a for a in ads if not a["enoughData"]]

    if kind == "store":
        a = hit
        if a["passes"] == 0:
            return f"{a['store']} todavía no tuvo pasadas en {period}." + src
        msg = [f"{a['store']} en {period}:",
               f"• Pasaron {a['passes']} personas con su aviso al aire.",
               f"• Se frenaron {a['stops']} ({pct(a['stopRate'])}), en promedio {secs(a['avgStopMs'])}.",
               f"• Se acercaron {a['approaches']} ({pct(a['approachRate'])}) y vieron la promo {a['offers']} veces."]
        if a["likes"] or a["dislikes"]:
            msg.append(f"• Botones: 👍 {a['likes']} · 👎 {a['dislikes']}.")
        if a["offer"]:
            msg.append(f"• Promo al aire: «{a['offer']}».")
        if not a["enoughData"]:
            msg.append(f"Con menos de {MIN_PASSES} pasadas todavía no se puede comparar con los otros locales.")
        return "\n".join(msg) + src

    if len(ok) < 2:
        return (f"Hay {insights['totalPasses']} pasadas en {period}, pero todavía no alcanzan para comparar: "
                f"necesito al menos {MIN_PASSES} por aviso en 2 locales." + src)

    ok.sort(key=lambda a: a["approachRate"], reverse=True)
    tail = f"\n(Sin datos suficientes todavía: {', '.join(a['store'] for a in few)}.)" if few else ""

    if kind == "rubro":
        g: dict[str, list[int]] = {}
        for a in ok:
            r = a["rubro"] or "Sin rubro"
            g.setdefault(r, [0, 0])
            g[r][0] += a["approaches"]
            g[r][1] += a["passes"]
        rows = sorted(g.items(), key=lambda kv: kv[1][0] / kv[1][1], reverse=True)
        body = "\n".join(f"• {r}: se acercó el {pct(ap / ps)} ({ap} de {ps})" for r, (ap, ps) in rows)
        return f"Por rubro, en {period}:\n{body}{tail}" + src

    if kind == "worst":
        w = ok[-1]
        best = ok[0]
        return (f"El aviso que menos acerca es el de {w['store']}: {pct(w['approachRate'])} "
                f"({w['approaches']} de {w['passes']}), contra {pct(best['approachRate'])} de {best['store']}."
                + (f"\nPromo actual: «{w['offer']}». " if w["offer"] else "\n")
                + "Conviene probar otra promo; el cambio lo aprueba el local antes de salir al aire."
                + tail + src)

    # ranking / summary
    win = insights.get("winner")
    head = ""
    if win:
        wa = next((a for a in ok if a["key"] == win["key"]), ok[0])
        head = (f"Va ganando {wa['store']}: se acercó el {pct(win['approachRate'])} de los que pasaron, "
                f"contra {pct(win['restRate'])} del resto.\n\n")
    body = "\n".join(f"{i}. {line(a)}" for i, a in enumerate(ok, 1))
    return f"{head}Ranking de {period}:\n{body}{tail}" + src


def reply(text: str, device: str = DEVICE) -> str:
    """Punto de entrada: pregunta → respuesta (pide los datos a la API)."""
    days, _ = days_from(text)
    try:
        insights, playlist = fetch(device, days)
    except Exception:
        return "No pude leer los datos de la estación en este momento. Probá de nuevo en un minuto."
    if not insights.get("ok"):
        return "La estación no devolvió datos válidos. Probá de nuevo en un minuto."
    return answer(text, insights, playlist)


# ---------------------------------------------------------------- agente (uAgents)

try:
    from uagents import Agent, Context, Protocol
    from uagents_core.contrib.protocols.chat import (
        ChatAcknowledgement,
        ChatMessage,
        EndSessionContent,
        TextContent,
        chat_protocol_spec,
    )
except ImportError:  # permite testear answer() sin uagents
    Agent = None

if Agent is not None:
    SEED = os.environ.get("AGENT_SEED")
    if SEED:  # local, con mailbox de Agentverse
        agent = Agent(name="trendscope-concierge", seed=SEED, port=8002,
                      mailbox=True, publish_agent_details=True)
    elif "agent" not in globals():  # alojado en Agentverse: el entorno ya trae `agent`
        agent = Agent()

    chat = Protocol(spec=chat_protocol_spec)

    def _now() -> datetime:
        return datetime.now(timezone.utc)

    @chat.on_message(ChatMessage)
    async def on_chat(ctx: Context, sender: str, msg: ChatMessage):
        await ctx.send(sender, ChatAcknowledgement(timestamp=_now(), acknowledged_msg_id=msg.msg_id))
        text = "".join(c.text for c in msg.content if isinstance(c, TextContent)).strip()
        out = reply(text)
        ctx.logger.info(f"pregunta: {text[:80]!r}")
        await ctx.send(sender, ChatMessage(
            timestamp=_now(), msg_id=uuid4(),
            content=[TextContent(type="text", text=out), EndSessionContent(type="end-session")]))

    @chat.on_message(ChatAcknowledgement)
    async def on_ack(ctx: Context, sender: str, msg: ChatAcknowledgement):
        pass

    agent.include(chat, publish_manifest=True)

    if __name__ == "__main__" and SEED:  # alojado, Agentverse lo arranca solo
        agent.run()

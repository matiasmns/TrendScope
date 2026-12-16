"""Tests del Concierge sin red ni uagents: python -I agent/test_concierge.py

Datos de ejemplo de un shopping con locales inventados (no son comercios reales).
"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from concierge import answer, intent, merge  # noqa: E402


def ad(key, passes, stops, approaches, ms=4000, likes=0, dislikes=0):
    return {"key": key, "passes": passes, "stops": stops, "approaches": approaches,
            "offers": approaches, "likes": likes, "dislikes": dislikes, "avgStopMs": ms,
            "stopRate": stops / passes if passes else None,
            "approachRate": approaches / passes if passes else None,
            "enoughData": passes >= 10}


INS = {"ok": True, "device": "shopping-demo", "days": 7, "totalPasses": 125, "totalApproaches": 23,
       "ads": [ad("A", 40, 18, 12, likes=5), ad("B", 30, 9, 3, dislikes=2), ad("C", 50, 20, 8), ad("D", 5, 2, 0)],
       "winner": {"key": "A", "approachRate": 0.3, "restRate": 11 / 80}}
PL = {"ads": [
    {"key": "A", "store": "Café Central", "rubro": "Gastronomía", "headline": "Café + medialuna",
     "offer": {"title": "Medialuna de regalo"}},
    {"key": "B", "store": "Zapas Norte", "rubro": "Calzado", "headline": "Pisá fuerte"},
    {"key": "C", "store": "Moda Sur", "rubro": "Indumentaria", "headline": "Nueva temporada"},
    {"key": "D", "store": "Juegolandia", "rubro": "Entretenimiento", "headline": "Fichas extra"},
]}
EMPTY = {"ok": True, "device": "shopping-demo", "totalPasses": 0, "ads": [ad("A", 0, 0, 0)], "winner": None}

ads = merge(INS, PL)
assert intent("¿Cómo le fue a café central?", ads)[1]["key"] == "A"
assert intent("y el aviso b?", ads)[1]["key"] == "B"
assert intent("¿qué rubro funciona mejor?", ads)[0] == "rubro"
assert intent("¿qué promo conviene cambiar?", ads)[0] == "worst"
assert intent("hola", ads)[0] == "help"

r = answer("¿Qué local hizo frenar más gente?", INS, PL)
assert r.startswith("Va ganando Café Central: se acercó el 30%"), r
assert "Juegolandia" in r and "Sin datos suficientes" in r  # D tiene 5 pasadas
assert "Fuente: 125 pasadas" in r

r = answer("¿Qué promo conviene cambiar?", INS, PL)
assert "Zapas Norte: 10%" in r and "aprueba el local" in r, r

r = answer("¿qué rubro funciona mejor?", INS, PL)
assert r.index("Gastronomía") < r.index("Indumentaria") < r.index("Calzado"), r

r = answer("¿Cómo le fue a Juegolandia?", INS, PL)
assert "todavía no se puede comparar" in r, r

r = answer("¿Cómo le fue a Café Central hoy?", INS, PL)
assert "Medialuna de regalo" in r and "👍 5" in r and "hoy" in r, r

r = answer("resumen", EMPTY, PL)
assert "Todavía no hay pasadas" in r, r

for txt in [answer(q, INS, PL) for q in ("ranking", "rubro", "cambiar", "café central", "hola")]:
    low = txt.lower()
    assert "miró" not in low and "atención" not in low, txt  # lenguaje honesto

print("OK · 13 chequeos")
print("\n--- ejemplo ---\n" + answer("¿Qué local hizo frenar más gente esta semana?", INS, PL))

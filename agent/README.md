# Concierge de TrendScope (Fetch.ai · ASI:One)

Agente con Chat Protocol que responde preguntas del **shopping y sus locales** con los números del tótem:
qué local hace frenar y acercar a más gente, cómo le fue a un local, qué rubro funciona mejor y qué promo conviene cambiar.

- Lee `GET /api/insights` y `GET /api/devices/{id}/playlist` de la app en Vercel. **Los números salen de ahí**, nunca de un LLM.
- Habla de "se frenó" y "se acercó" (nunca "miró"). Con menos de 10 pasadas por aviso dice que todavía no se puede comparar.
- No publica promos: solo informa. Cada promo la aprueba el local.

## Probar sin red
```powershell
python -I agent/test_concierge.py
```

## Publicarlo en Agentverse (alojado, gratis, sigue prendido del 21 al 23 dic)
1. Entrá a agentverse.ai con tu cuenta → **Agents → Launch an Agent → Blank Agent** (alojado).
2. Nombre: `TrendScope Concierge`. Pegá el contenido de `concierge.py` en `agent.py` y apretá **Start**.
3. En **Overview** completá la descripción (README del agente) en inglés para que ASI:One lo encuentre:
   "Answers how each store's ad performs on a mall totem: who stopped, who approached, best store and category. Numbers from real sensor data, no camera."
4. Abrí **Chat with Agent** y probá: "¿Qué local hizo frenar más gente esta semana?".
5. Buscalo en asi1.ai por el nombre y chateá desde ahí.

## Correr local (mailbox)
```powershell
py -3.12 -m venv agent\.venv ; agent\.venv\Scripts\pip install -r agent\requirements.txt
$env:AGENT_SEED="<frase-secreta-larga>" ; agent\.venv\Scripts\python agent\concierge.py
```
Opcionales: `TS_API` (otra URL de la app) y `TS_DEVICE` (otro tótem, por defecto `filomena-01`).

## Próximo
- Tótem del shopping con `store` y `rubro` por aviso en la playlist del servidor (hoy la de fábrica es La Filomena).
- Entender preguntas libres con Shelled o Gemini **solo para la intención**; los números siguen saliendo de la API.
- Jurado: predice qué local va a ganar y después se compara con la calle.

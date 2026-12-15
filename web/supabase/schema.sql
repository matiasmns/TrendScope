-- TrendScope Station · esquema de la nube (día 13)
-- Correr una vez en Supabase → SQL Editor.

create table if not exists public.events (
  id           bigserial primary key,
  device_id    text        not null,
  uid          text        not null,                   -- id del evento generado en el ESP32 (idempotencia)
  type         text        not null check (type in ('session', 'vote')),
  kind         text        check (kind in ('pass', 'stop', 'approach', 'staff')),
  ad           text        check (ad ~ '^[A-E]$'),      -- publicidad al aire al empezar
  approach_ad  text        check (approach_ad ~ '^[A-E]$'),
  duration_ms  integer     check (duration_ms >= 0),
  min_cm       real,
  offered      boolean,
  offer_code   text,
  vote         smallint    check (vote in (-1, 1)),
  occurred_at  timestamptz not null,                   -- la calcula el servidor (received_at - age_ms)
  received_at  timestamptz not null default now(),
  unique (device_id, uid)
);

create index if not exists events_device_time on public.events (device_id, occurred_at);

-- Solo el servidor (service role) lee y escribe: RLS activado sin políticas públicas.
alter table public.events enable row level security;

-- Parte B (días 14-17): insights del Analista, predicciones del Jurado, ofertas en draft/approved,
-- playlist aprobada y auditoría de agentes. Ver docs/arquitectura-agentes.md.

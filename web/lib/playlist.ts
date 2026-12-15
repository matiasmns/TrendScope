// Playlist de fábrica: espejo de las 5 publicidades del firmware (La Filomena).
// En la parte B la reemplaza la playlist aprobada por el dueño (tabla playlists).
const MEDIA = "https://raw.githubusercontent.com/matiasmns/TrendScope/main/media/";

export type PlaylistAd = {
  key: string;
  style: string;
  headline: string;
  sub: string;
  image: string;
  offer: { title: string; text: string; short: string };
};
export type Playlist = { version: number; ads: PlaylistAd[] };

export const DEFAULT_PLAYLIST: Playlist = {
  version: 1,
  ads: [
    { key: "A", style: "Bodegón clásico", headline: "Langostinos al Fernet", sub: "La especialidad de la casa · Cocina casera desde 2007", image: "",
      offer: { title: "Postre de la casa, de regalo", text: "Pedí tus Langostinos al Fernet y el postre de la casa va por nosotros.", short: "postre de regalo con los Langostinos al Fernet" } },
    { key: "B", style: "Urbana", headline: "Rabas. Langostinos. Birra.", sub: "Combo Dúo Marino para 2 · España y Colón", image: MEDIA + "rabas-volcan.jpg",
      offer: { title: "Una pinta Heller de regalo", text: "Mostrá este código con tu Combo Dúo Marino y la tercera pinta corre por la casa.", short: "pinta de regalo con el Combo Duo Marino" } },
    { key: "C", style: "Cinematográfica", headline: "Sabores que narran el mar", sub: "Picada Josefa para compartir · pesca fresca del puerto", image: MEDIA + "c.jpg",
      offer: { title: "10% off en tu picada", text: "Con este código, 10% de descuento en la Picada Josefa para tu mesa.", short: "10% off en la Picada Josefa" } },
    { key: "D", style: "Fresca de playa", headline: "Rabas a la Provenzal", sub: "Crocantes, con ajo y perejil · para picar frente al mar", image: MEDIA + "d.jpg",
      offer: { title: "Una limonada de regalo", text: "Pedí tus Rabas a la Provenzal y la limonada de la casa va por nosotros.", short: "limonada de regalo con las Rabas a la Provenzal" } },
    { key: "E", style: "Pop", headline: "Pizza negra", sub: "Masa artesanal con tinta de calamar · probá algo distinto", image: MEDIA + "e.jpg",
      offer: { title: "¡Fainá de regalo!", text: "Con tu pizza con tinta de calamar, la porción de fainá corre por la casa.", short: "faina de regalo con la pizza con tinta de calamar" } },
  ],
};

export function adName(key: string): string {
  return DEFAULT_PLAYLIST.ads.find((a) => a.key === key)?.headline ?? key;
}

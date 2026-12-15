import type { Metadata } from "next";
import "./globals.css";

export const metadata: Metadata = {
  title: "TrendScope Station",
  description: "Qué publicidad hace frenar y acercar a la gente, medido en un local real. Sin cámaras.",
};

export default function RootLayout({ children }: { children: React.ReactNode }) {
  return (
    <html lang="es">
      <body>{children}</body>
    </html>
  );
}

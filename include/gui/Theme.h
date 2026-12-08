/**
 * @file Theme.h
 * @brief Paleta e folha de estilo da GUI (tema escuro com laranja da logo).
 *
 * Todas as cores ficam aqui: para ajustar a identidade visual basta alterar este arquivo.
 */

#pragma once

#include <QString>

namespace mecanica360::gui::theme {

inline constexpr const char* kBackground = "#0E1A1F";   ///< Fundo da janela.
inline constexpr const char* kSurface = "#15272E";      ///< Painéis e campos (azul-petróleo da logo).
inline constexpr const char* kSurfaceAlt = "#1D343D";   ///< Item em foco/selecionado.
inline constexpr const char* kBorder = "#2C434D";       ///< Bordas discretas.
inline constexpr const char* kText = "#EAF0F2";         ///< Texto principal.
inline constexpr const char* kTextMuted = "#8FA3AB";    ///< Texto secundário.
inline constexpr const char* kAccent = "#FA5B02";       ///< Laranja da logo.
inline constexpr const char* kAccentHover = "#FF7A2B"; ///< Laranja em hover.
inline constexpr const char* kDanger = "#FF6B6F";       ///< Erros (vermelho, distinto do laranja).

/// @brief Folha de estilo Qt (QSS) aplicada à janela principal.
QString styleSheet();

}  // namespace mecanica360::gui::theme

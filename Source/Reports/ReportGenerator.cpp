#include "ReportGenerator.h"
#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <vector>

namespace DoctorMix
{
    namespace
    {
        std::string fmt (float v, int dec = 1)
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision (dec) << v;
            return oss.str();
        }

        // Convert UTF-8 Spanish text into WinAnsiEncoding bytes & escape PDF string literals
        std::string utf8ToPdfWinAnsi (const std::string& input)
        {
            std::string out;
            out.reserve (input.size() + 16);

            auto appendByte = [&] (unsigned char c) {
                if (c == '(' || c == ')' || c == '\\')
                {
                    out.push_back ('\\');
                    out.push_back (static_cast<char> (c));
                }
                else if (c < 32)
                {
                    out.push_back (' ');
                }
                else
                {
                    out.push_back (static_cast<char> (c));
                }
            };

            size_t i = 0;
            while (i < input.size())
            {
                const unsigned char b0 = static_cast<unsigned char> (input[i]);
                uint32_t cp = '?';

                if (b0 < 0x80)
                {
                    cp = b0;
                    i += 1;
                }
                else if ((b0 & 0xE0) == 0xC0 && i + 1 < input.size())
                {
                    cp = ((b0 & 0x1F) << 6) | (static_cast<unsigned char> (input[i + 1]) & 0x3F);
                    i += 2;
                }
                else if ((b0 & 0xF0) == 0xE0 && i + 2 < input.size())
                {
                    cp = ((b0 & 0x0F) << 12)
                       | ((static_cast<unsigned char> (input[i + 1]) & 0x3F) << 6)
                       | (static_cast<unsigned char> (input[i + 2]) & 0x3F);
                    i += 3;
                }
                else if ((b0 & 0xF8) == 0xF0 && i + 3 < input.size())
                {
                    i += 4;
                    cp = '?';
                }
                else
                {
                    i += 1;
                }

                // Direct mapping for ASCII and ISO-8859-1 / Spanish accents (0xA0..0xFF)
                if (cp >= 0x20 && cp <= 0xFF)
                    appendByte (static_cast<unsigned char> (cp));
                else if (cp == 0x2013) // en-dash
                    appendByte (0x96);
                else if (cp == 0x2014) // em-dash
                    appendByte (0x97);
                else if (cp == 0x2022) // bullet
                    appendByte (0x95);
                else
                    appendByte ('?');
            }
            return out;
        }

        // Word-wrap UTF-8 string into lines of at most maxChars code points
        std::vector<std::string> wrapLine (const std::string& text, size_t maxChars)
        {
            std::vector<std::string> lines;
            if (text.empty())
                return lines;

            std::istringstream iss (text);
            std::string word;
            std::string current;
            size_t currentLen = 0;

            auto countCp = [] (const std::string& s) {
                size_t n = 0;
                for (char ch : s)
                    if ((static_cast<unsigned char> (ch) & 0xC0) != 0x80) ++n;
                return n;
            };

            while (iss >> word)
            {
                const size_t wLen = countCp (word);
                if (current.empty())
                {
                    current = word;
                    currentLen = wLen;
                }
                else if (currentLen + 1 + wLen <= maxChars)
                {
                    current += " " + word;
                    currentLen += 1 + wLen;
                }
                else
                {
                    lines.push_back (current);
                    current = word;
                    currentLen = wLen;
                }
            }
            if (! current.empty())
                lines.push_back (current);

            return lines;
        }
    }

    std::string ReportGenerator::buildPlainTextReport (const AnalysisSnapshot& snapshot,
                                                       const MixDiagnosisResult& diagnosis)
    {
        std::ostringstream oss;
        oss << "====================================================================\n";
        oss << "  DOCTOR MIX  |  JL PRODUCIENDO  |  ANALIZADOR DE MEZCLA INTELIGENTE\n";
        oss << "  ANALIZA · MEJORA · PRODUCE MEJOR\n";
        oss << "====================================================================\n\n";

        oss << "Fecha: " << diagnosis.timestamp << "\n";
        oss << "Modo Musical: " << getMusicModeName (diagnosis.mode) << "\n";
        oss << "Frecuencia de Muestreo: " << static_cast<int> (snapshot.sampleRate) << " Hz\n";
        oss << "Duraci\xC3\xB3n Analizada: " << fmt (snapshot.elapsedSeconds) << " seg. (audio activo: "
            << fmt (snapshot.activeSeconds) << " seg.)\n";
        oss << "Versi\xC3\xB3n del Plugin: " << Brand::kVersion << "\n\n";

        if (! diagnosis.hasValidAnalysis)
        {
            oss << "ESTADO: AN\xC3\x81LISIS INSUFICIENTE\n";
            oss << diagnosis.adviceSummary << "\n";
            oss << "Acci\xC3\xB3n sugerida: " << diagnosis.adviceAction << "\n";
            return oss.str();
        }

        oss << "RESULTADO GENERAL: " << diagnosis.overallScore << " / 100 — " << diagnosis.overallVerdict << "\n\n";

        oss << "--- RESUMEN POR SECCI\xC3\x93N ---\n";
        oss << "Voz Principal (Est.): " << diagnosis.vocalCard.statusText       << " | " << diagnosis.vocalCard.detailText       << "\n";
        oss << "Graves:               " << diagnosis.bassCard.statusText        << " | " << diagnosis.bassCard.detailText        << "\n";
        oss << "Medios:               " << diagnosis.midCard.statusText         << " | " << diagnosis.midCard.detailText         << "\n";
        oss << "Agudos:               " << diagnosis.highCard.statusText        << " | " << diagnosis.highCard.detailText        << "\n";
        oss << "Din\xC3\xA1mica:             " << diagnosis.dynamicsCard.statusText    << " | " << diagnosis.dynamicsCard.detailText    << "\n";
        oss << "Compresi\xC3\xB3n:          " << diagnosis.compressionCard.statusText << " | " << diagnosis.compressionCard.detailText << "\n";
        oss << "Est\xC3\xA9reo:              " << diagnosis.stereoCard.statusText      << " | " << diagnosis.stereoCard.detailText      << "\n\n";

        oss << "--- MEDICIONES F\xC3\x8DSICAS ---\n";
        oss << "  " << diagnosis.frequencySummary << "\n";
        oss << "  " << diagnosis.vocalSummary     << "\n";
        oss << "  " << diagnosis.dynamicsSummary  << "\n";
        oss << "  " << diagnosis.stereoSummary    << "\n";
        oss << "  Clipping detectado: " << (snapshot.levels.clippingDetected ? "S\xC3\xAD" : "No")
            << " (" << snapshot.levels.clippedSamples << " muestras)\n\n";

        oss << "--- PUNTOS FUERTES ---\n";
        if (diagnosis.strengths.empty())
            oss << "  (Ninguno destacado por encima del umbral.)\n";
        else
            for (const auto& s : diagnosis.strengths) oss << "  + " << s << "\n";

        oss << "\n--- PROBLEMAS DETECTADOS ---\n";
        if (diagnosis.detectedIssues.empty())
            oss << "  No se detectaron problemas cr\xC3\xADticos.\n";
        else
            for (const auto& iss : diagnosis.detectedIssues) oss << "  ! " << iss << "\n";

        oss << "\n--- RECOMENDACIONES PRIORIZADAS ---\n";
        for (const auto& rec : diagnosis.recommendations)
        {
            oss << "  [" << rec.severity << "] " << rec.category << ": " << rec.issue << "\n";
            oss << "      -> " << rec.action << "\n";
        }

        oss << "\nNota t\xC3\xA9" "cnica: DOCTOR MIX no modifica el audio original. La detecci\xC3\xB3n vocal es una\n";
        oss << "estimaci\xC3\xB3n espectral y de campo Mid/Side sobre la mezcla est\xC3\xA9reo.\n";
        return oss.str();
    }

    bool ReportGenerator::exportToText (const juce::File& targetFile,
                                        const AnalysisSnapshot& snapshot,
                                        const MixDiagnosisResult& diagnosis,
                                        std::string& outError)
    {
        const std::string content = buildPlainTextReport (snapshot, diagnosis);
        if (! targetFile.replaceWithText (juce::String::fromUTF8 (content.c_str())))
        {
            outError = "No se pudo escribir el archivo de texto.";
            return false;
        }
        return true;
    }

    bool ReportGenerator::exportToPdf (const juce::File& targetFile,
                                       const AnalysisSnapshot& snapshot,
                                       const MixDiagnosisResult& diagnosis,
                                       std::string& outError)
    {
        // Build clean single/multi-page PDF 1.4 using Helvetica / Helvetica-Bold with WinAnsiEncoding
        constexpr float pageW = 595.0f; // A4 portrait
        constexpr float pageH = 842.0f;
        constexpr float marginX = 44.0f;

        std::vector<std::string> pageStreams;
        std::ostringstream cs;
        float y = pageH;

        auto drawRect = [&] (float x, float bottomY, float w, float h, float r, float g, float b) {
            cs << std::fixed << std::setprecision (3)
               << r << " " << g << " " << b << " rg "
               << std::setprecision (1)
               << x << " " << bottomY << " " << w << " " << h << " re f\n";
        };

        auto drawStrokeRect = [&] (float x, float bottomY, float w, float h, float r, float g, float b, float lw = 0.7f) {
            cs << std::fixed << std::setprecision (3)
               << r << " " << g << " " << b << " RG "
               << lw << " w "
               << std::setprecision (1)
               << x << " " << bottomY << " " << w << " " << h << " re S\n";
        };

        auto drawText = [&] (float x, float textY, const std::string& text, bool bold, float size,
                             float r, float g, float b) {
            cs << "BT " << (bold ? "/F2 " : "/F1 ") << std::fixed << std::setprecision (1) << size << " Tf "
               << std::setprecision (3) << r << " " << g << " " << b << " rg "
               << std::setprecision (1) << x << " " << textY << " Td ("
               << utf8ToPdfWinAnsi (text) << ") Tj ET\n";
        };

        auto startNewPage = [&] (bool isFirst) {
            if (! isFirst)
            {
                // Footer before closing page
                drawRect (marginX, 34.0f, pageW - 2.0f * marginX, 0.8f, 0.78f, 0.62f, 0.22f);
                drawText (marginX, 20.0f, "DOCTOR MIX - JL PRODUCIENDO  |  ANALIZA · MEJORA · PRODUCE MEJOR", false, 8.0f, 0.45f, 0.47f, 0.52f);
                pageStreams.push_back (cs.str());
                cs.str ("");
                cs.clear();
            }

            // Header banner (dark obsidian + gold bar)
            const float bannerH = isFirst ? 82.0f : 42.0f;
            drawRect (0.0f, pageH - bannerH, pageW, bannerH, 0.05f, 0.055f, 0.07f);
            drawRect (0.0f, pageH - bannerH, pageW, 2.5f, 0.89f, 0.69f, 0.27f);

            if (isFirst)
            {
                drawText (marginX, pageH - 36.0f, "DOCTOR", true, 24.0f, 0.94f, 0.95f, 0.97f);
                drawText (marginX + 106.0f, pageH - 36.0f, "MIX", true, 24.0f, 0.91f, 0.71f, 0.28f);
                drawText (marginX, pageH - 54.0f, "ANALIZADOR DE MEZCLA INTELIGENTE  |  INFORME T\xC3\x89" "CNICO", false, 9.5f, 0.78f, 0.80f, 0.85f);
                drawText (marginX, pageH - 68.0f, "JL PRODUCIENDO  ·  M\xC3\x9A" "SICA CON ALMA", true, 8.5f, 0.91f, 0.71f, 0.28f);
                drawText (pageW - marginX - 115.0f, pageH - 38.0f, "v" + std::string (Brand::kVersion), false, 9.0f, 0.70f, 0.72f, 0.78f);
                y = pageH - bannerH - 22.0f;
            }
            else
            {
                drawText (marginX, pageH - 27.0f, "DOCTOR MIX  |  JL PRODUCIENDO (continuaci\xC3\xB3n)", true, 11.0f, 0.91f, 0.71f, 0.28f);
                y = pageH - bannerH - 22.0f;
            }
        };

        auto ensureSpace = [&] (float needed) {
            if (y - needed < 54.0f)
                startNewPage (false);
        };

        auto sectionTitle = [&] (const std::string& title) {
            ensureSpace (32.0f);
            drawRect (marginX, y - 3.0f, 3.5f, 13.0f, 0.89f, 0.69f, 0.27f);
            drawText (marginX + 9.0f, y, title, true, 11.0f, 0.12f, 0.13f, 0.16f);
            y -= 7.0f;
            drawRect (marginX, y, pageW - 2.0f * marginX, 0.5f, 0.80f, 0.82f, 0.86f);
            y -= 14.0f;
        };

        auto writeWrapped = [&] (const std::string& text, float xOffset, float size, bool bold,
                                 float r, float g, float b, size_t maxChars) {
            const auto lines = wrapLine (text, maxChars);
            for (const auto& line : lines)
            {
                ensureSpace (size + 5.0f);
                drawText (marginX + xOffset, y, line, bold, size, r, g, b);
                y -= (size + 4.5f);
            }
        };

        startNewPage (true);

        // Metadata box
        drawRect (marginX, y - 50.0f, pageW - 2.0f * marginX, 56.0f, 0.95f, 0.95f, 0.965f);
        drawStrokeRect (marginX, y - 50.0f, pageW - 2.0f * marginX, 56.0f, 0.78f, 0.80f, 0.84f);

        drawText (marginX + 12.0f, y - 10.0f, "Modo Musical: " + std::string (getMusicModeName (diagnosis.mode)), true, 9.5f, 0.12f, 0.13f, 0.16f);
        drawText (marginX + 12.0f, y - 25.0f, "Fecha: " + diagnosis.timestamp, false, 9.0f, 0.28f, 0.30f, 0.35f);
        drawText (marginX + 12.0f, y - 40.0f, "Duraci\xC3\xB3n: " + fmt (snapshot.elapsedSeconds) + " s (audio activo: " + fmt (snapshot.activeSeconds) + " s)", false, 9.0f, 0.28f, 0.30f, 0.35f);

        drawText (marginX + 300.0f, y - 10.0f, "Sample Rate: " + std::to_string (static_cast<int> (snapshot.sampleRate)) + " Hz", false, 9.0f, 0.28f, 0.30f, 0.35f);
        if (diagnosis.hasValidAnalysis)
        {
            drawText (marginX + 300.0f, y - 28.0f, "Puntuaci\xC3\xB3n: " + std::to_string (diagnosis.overallScore) + " / 100", true, 12.0f, 0.72f, 0.50f, 0.08f);
            drawText (marginX + 300.0f, y - 42.0f, diagnosis.overallVerdict, true, 9.0f, 0.18f, 0.20f, 0.24f);
        }
        else
        {
            drawText (marginX + 300.0f, y - 28.0f, "Estado: Insuficiente", true, 11.0f, 0.75f, 0.30f, 0.10f);
        }
        y -= 68.0f;

        if (! diagnosis.hasValidAnalysis)
        {
            sectionTitle ("ESTADO DEL AN\xC3\x81LISIS");
            writeWrapped (diagnosis.adviceSummary, 0.0f, 10.0f, false, 0.18f, 0.20f, 0.24f, 90);
            y -= 8.0f;
            writeWrapped ("Acci\xC3\xB3n sugerida: " + diagnosis.adviceAction, 0.0f, 10.0f, true, 0.12f, 0.13f, 0.16f, 88);
        }
        else
        {
            sectionTitle ("RESUMEN POR SECCI\xC3\x93N");
            const std::vector<const CardDiagnosis*> cards = {
                &diagnosis.vocalCard, &diagnosis.bassCard, &diagnosis.midCard,
                &diagnosis.highCard, &diagnosis.dynamicsCard, &diagnosis.compressionCard,
                &diagnosis.stereoCard
            };

            for (const auto* card : cards)
            {
                ensureSpace (22.0f);
                drawRect (marginX, y - 5.0f, pageW - 2.0f * marginX, 18.0f, 0.975f, 0.975f, 0.985f);
                drawText (marginX + 8.0f, y, card->title, true, 9.2f, 0.12f, 0.13f, 0.16f);

                float sr = 0.28f, sg = 0.30f, sb = 0.35f;
                if (card->status == StatusLevel::Good)     { sr = 0.08f; sg = 0.56f; sb = 0.24f; }
                if (card->status == StatusLevel::Warning)  { sr = 0.78f; sg = 0.48f; sb = 0.04f; }
                if (card->status == StatusLevel::Critical) { sr = 0.78f; sg = 0.20f; sb = 0.08f; }

                drawText (marginX + 125.0f, y, card->statusText, true, 9.2f, sr, sg, sb);
                drawText (marginX + 245.0f, y, card->detailText, false, 8.8f, 0.28f, 0.30f, 0.35f);
                y -= 21.0f;
            }
            y -= 6.0f;

            sectionTitle ("MEDICIONES T\xC3\x89" "CNICAS");
            writeWrapped (diagnosis.frequencySummary, 4.0f, 8.8f, false, 0.18f, 0.20f, 0.24f, 96);
            writeWrapped (diagnosis.vocalSummary,     4.0f, 8.8f, false, 0.18f, 0.20f, 0.24f, 96);
            writeWrapped (diagnosis.dynamicsSummary,  4.0f, 8.8f, false, 0.18f, 0.20f, 0.24f, 96);
            writeWrapped (diagnosis.stereoSummary,    4.0f, 8.8f, false, 0.18f, 0.20f, 0.24f, 96);
            y -= 6.0f;

            sectionTitle ("PUNTOS FUERTES");
            if (diagnosis.strengths.empty())
                writeWrapped ("Sin puntos destacados registrados.", 6.0f, 9.0f, false, 0.35f, 0.37f, 0.42f, 94);
            else
                for (const auto& s : diagnosis.strengths)
                    writeWrapped ("+ " + s, 6.0f, 9.0f, false, 0.08f, 0.48f, 0.20f, 94);
            y -= 6.0f;

            sectionTitle ("PROBLEMAS DETECTADOS");
            if (diagnosis.detectedIssues.empty())
                writeWrapped ("No se detectaron problemas cr\xC3\xADticos.", 6.0f, 9.0f, false, 0.08f, 0.48f, 0.20f, 94);
            else
                for (const auto& iss : diagnosis.detectedIssues)
                    writeWrapped ("! " + iss, 6.0f, 9.0f, false, 0.68f, 0.24f, 0.06f, 94);
            y -= 6.0f;

            sectionTitle ("RECOMENDACIONES PRIORIZADAS");
            for (const auto& rec : diagnosis.recommendations)
            {
                ensureSpace (32.0f);
                writeWrapped ("[" + rec.severity + "] " + rec.category + " - " + rec.issue,
                              6.0f, 9.2f, true, 0.12f, 0.13f, 0.16f, 92);
                writeWrapped ("Acci\xC3\xB3n: " + rec.action,
                              14.0f, 8.8f, false, 0.25f, 0.27f, 0.32f, 90);
                y -= 4.0f;
            }
        }

        // Disclaimer
        y -= 8.0f;
        ensureSpace (32.0f);
        writeWrapped ("Nota: DOCTOR MIX es un analizador pasivo y no modifica el audio original. La detecci\xC3\xB3n vocal es una estimaci\xC3\xB3n basada en campo Mid/Side y no separa voces de forma perfecta.",
                      0.0f, 7.8f, false, 0.45f, 0.47f, 0.52f, 108);

        // Close last page
        drawRect (marginX, 34.0f, pageW - 2.0f * marginX, 0.8f, 0.78f, 0.62f, 0.22f);
        drawText (marginX, 20.0f, "DOCTOR MIX - JL PRODUCIENDO  |  ANALIZA · MEJORA · PRODUCE MEJOR", false, 8.0f, 0.45f, 0.47f, 0.52f);
        pageStreams.push_back (cs.str());

        // Assemble PDF 1.4 objects
        std::vector<std::string> objects;
        auto addObj = [&] (const std::string& body) -> int {
            objects.push_back (body);
            return static_cast<int> (objects.size()); // 1-based object number
        };

        const int catalogId = addObj (""); // placeholder 1
        const int pagesId   = addObj (""); // placeholder 2
        const int fontRegId = addObj ("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>");
        const int fontBoldId = addObj ("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold /Encoding /WinAnsiEncoding >>");

        std::vector<int> pageIds;
        for (const auto& stream : pageStreams)
        {
            std::ostringstream contentObj;
            contentObj << "<< /Length " << stream.size() << " >>\nstream\n" << stream << "endstream";
            const int contentId = addObj (contentObj.str());

            std::ostringstream pageObj;
            pageObj << "<< /Type /Page /Parent " << pagesId << " 0 R "
                    << "/MediaBox [0 0 " << pageW << " " << pageH << "] "
                    << "/Resources << /Font << /F1 " << fontRegId << " 0 R /F2 " << fontBoldId << " 0 R >> >> "
                    << "/Contents " << contentId << " 0 R >>";
            pageIds.push_back (addObj (pageObj.str()));
        }

        // Fill catalog and pages objects
        {
            std::ostringstream p;
            p << "<< /Type /Catalog /Pages " << pagesId << " 0 R >>";
            objects[static_cast<size_t> (catalogId - 1)] = p.str();
        }
        {
            std::ostringstream p;
            p << "<< /Type /Pages /Kids [ ";
            for (int id : pageIds) p << id << " 0 R ";
            p << "] /Count " << pageIds.size() << " >>";
            objects[static_cast<size_t> (pagesId - 1)] = p.str();
        }

        std::ostringstream pdf;
        pdf << "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n";
        std::vector<size_t> offsets (objects.size() + 1, 0);

        for (size_t i = 0; i < objects.size(); ++i)
        {
            offsets[i + 1] = static_cast<size_t> (pdf.tellp());
            pdf << (i + 1) << " 0 obj\n" << objects[i] << "\nendobj\n";
        }

        const size_t xrefPos = static_cast<size_t> (pdf.tellp());
        pdf << "xref\n0 " << (objects.size() + 1) << "\n";
        pdf << "0000000000 65535 f \n";
        for (size_t i = 1; i <= objects.size(); ++i)
            pdf << std::setw (10) << std::setfill ('0') << offsets[i] << " 00000 n \n";

        pdf << "trailer\n<< /Size " << (objects.size() + 1) << " /Root " << catalogId << " 0 R >>\n";
        pdf << "startxref\n" << xrefPos << "\n%%EOF\n";

        const std::string bytes = pdf.str();
        if (! targetFile.replaceWithData (bytes.data(), bytes.size()))
        {
            outError = "No se pudo guardar el archivo PDF en la ruta seleccionada.";
            return false;
        }
        return true;
    }
}

#pragma once

#include <juce_core/juce_core.h>
#include <memory>
#include <vector>

namespace bn
{
    //==========================================================================
    // HRTF telle que lue dans un fichier SOFA (SimpleFreeFieldHRIR), à sa
    // fréquence d'échantillonnage d'origine.
    struct HrtfSource
    {
        double sampleRate = 48000.0;
        int    length = 0;                 // échantillons par réponse
        int    numDirs = 0;
        std::vector<float> dirs;           // numDirs * 3 : vecteurs unitaires (x avant, y gauche, z haut)
        std::vector<float> irs;            // numDirs * 2 * length (gauche puis droite)
        std::vector<float> extraDelay;     // numDirs * 2, en échantillons (Data.Delay du fichier)
        juce::String name, description;

        static std::shared_ptr<HrtfSource> fromSofaFile   (const juce::File&, juce::String& error);
        static std::shared_ptr<HrtfSource> fromSofaMemory (const void* data, size_t size,
                                                           const juce::String& name, juce::String& error);
        static std::shared_ptr<HrtfSource> fromBinary     (const void* data, size_t size, const juce::String& name);
        static std::shared_ptr<HrtfSource> builtInKU100();
    };

    //==========================================================================
    // HRTF prête pour le rendu à une fréquence donnée : filtres à phase minimale
    // + retards interauraux séparés, normalisés (énergie moyenne des deux oreilles = 1 pour la direction frontale).
    struct HrtfSet
    {
        int    id = 0;                     // identifiant unique (changement de jeu)
        double sampleRate = 0.0;
        int    length = 0;
        int    numDirs = 0;
        std::vector<float> dirs;           // numDirs * 3
        std::vector<float> irs;            // numDirs * 2 * length
        std::vector<float> delays;         // numDirs * 2 (échantillons, >= 0)
        float  maxDelay = 0.0f;
        juce::String name, description;

        // Filtres interpolés (4 voisins les plus proches, pondération inverse
        // du carré de l'angle) pour une direction en degrés.
        // azimut : 0 = devant, +90 = gauche ; élévation : +90 = zénith.
        void interpolate (float azimuthDeg, float elevationDeg,
                          float* left, float* right, float& delayLeft, float& delayRight) const;
    };

    // Taille maximale des filtres et des retards à une fréquence donnée
    // (les réponses plus longues sont tronquées).
    int maxTapsFor  (double sampleRate);
    int maxDelayFor (double sampleRate);

    std::shared_ptr<const HrtfSet> prepareHrtf (const HrtfSource&, double sampleRate);

    inline void directionToVector (float azDeg, float elDeg, float* v)
    {
        const float az = juce::degreesToRadians (azDeg), el = juce::degreesToRadians (elDeg);
        v[0] = std::cos (el) * std::cos (az);
        v[1] = std::cos (el) * std::sin (az);
        v[2] = std::sin (el);
    }
}

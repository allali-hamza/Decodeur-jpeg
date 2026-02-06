# Décodeur JPEG

Un décodeur d'images JPEG implémenté en C, capable de convertir des fichiers JPEG en format PPM.

## Équipe

- Hamza ALLALI
- Mouad IKNE
- Stevens HASINIAINA

## Description

Ce projet implémente un décodeur JPEG avec support progressif de différents types d'images :
- Images 8x8 en niveaux de gris
- Images grises multi-blocs
- Images en couleur
- Images avec sous-échantillonnage

## Utilisation

Après compilation, lancer le programme avec :
```bash
./jpeg2ppm image.jpeg -o
```

L'option `-o` permet d'ouvrir automatiquement l'image résultante après la conversion.

## Planning de développement

| Version | Nom de code | Caractéristiques | Temps estimé |
|---------|-------------|------------------|--------------|
| 1 | Invader | Décodeur d'images 8x8 en niveaux de gris | J+4 |
| 2 | Noir et blanc | Extension à des images grises comportant plusieurs blocs | J+6 |
| 3 | Couleur | Extension à des images en couleur | J+8 |
| 4 | Sous-ech | Extension avec des images avec sous-échantillonnage | J+10 |
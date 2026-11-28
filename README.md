# Adventure of the Kingdom - PSP

Proyecto inicial de plataformas 2D para PSP, creado como juego original.

## Controles
- Cruceta izquierda/derecha: moverse
- X: saltar
- Cuadrado: atacar con espada
- R: correr
- START: reiniciar después de ganar o perder
- SELECT: salir

## Compilar
El proyecto usa PSPSDK. En un entorno con PSPSDK instalado:

```sh
make
```

El resultado es `EBOOT.PBP`.

También incluye GitHub Actions. Sube el contenido del ZIP a la raíz de un repositorio GitHub y abre la pestaña Actions. Cuando la compilación termine correctamente, descarga el artefacto `Adventure-of-the-Kingdom-EBOOT`.

## Nota
Es una primera versión jugable/prototipo 2D. Comprueba el resultado en un emulador PSP o en una PSP compatible. Los gráficos son formas sencillas dibujadas con PSP GU; no incluye todavía música ni sprites finales.

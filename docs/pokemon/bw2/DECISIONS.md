# Decisiones

## D01. Módulo independiente en el launcher

Separar los modelos de Pokémon de los manifiestos e instaladores Wii. Reutilizar SDL, ImGui, preferencias y el parser JSON existente. La biblioteca del módulo ofrecerá tipos consumibles sin SDL por el adapter y las pruebas.

## D02. Recursos originales

Crear ilustraciones pixeladas y sonidos de interfaz propios. Los nombres de las ediciones sirven para identificarlas. El repositorio recibe únicamente código y Markdown, sin volcados, guardados ni recursos del juego.

## D03. Demostración local separada

Compilar la demostración de interfaz mediante una opción explícita y mantenerla apagada por defecto. El contrato de producción parte de capacidades no disponibles hasta que exista un proveedor verificado.

## D04. Apoyo a QA

Skill oficial screenshot instalada desde openai/skills@49f948faa9258a0c61caceaf225e179651397431. El script Windows usa System.Drawing y escritura local. Sin ejecución durante instalación. Para QA, preferir las capturas del propio launcher.

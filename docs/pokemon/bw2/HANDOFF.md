# Relevo Pokémon V3

**Rama local:** `codex/pokemon-ui-v3`. Base `ac4aa3f`, código del módulo `12b99f9`. Revisar [ENTREGA_UI.md](ENTREGA_UI.md), [CONTRATO_UI_PORT.md](CONTRATO_UI_PORT.md), [TESTS.md](TESTS.md) y [STATUS.md](STATUS.md). La especificación y los once documentos V3 están en [plan](plan/README.md).

El módulo de Update 1 está integrado en el launcher. La revisión visual explícita del usuario sigue pendiente. El piloto no tiene un runtime verificable conectado. En producción el catálogo y los editores están accesibles con estados pendientes, y el fixture de pruebas se compila únicamente con la opción local de QA.

## Próximo ticket

Revisar la CLI del SHA fijado y documentar el estado inicial real de cada edición, diferencias de idioma/revisión, archivos en `GEN5_STATE_DIR`, settings y operaciones asíncronas. Tras la aprobación del usuario, seguir F0/F1 y F5 del [workflow de Claude](plan/WORKFLOW.md). Conservar el UI y comprobar primero Blanco 2 y Negro 2 por separado. Las pruebas de Randomlocke, Dualocke y Supabase del modelo requieren validación con sus proveedores reales cuando existan.

Los resultados de QA dejan constancia de la ventana mínima, escalas, navegación, fixture de instalación y regresiones del launcher. El mando físico, audio audible, confirmación de soporte de ROM en español y revisión visual del usuario quedan abiertos.

# Módulos nativos BufferPool, checksum e ICMP

**Fuentes:** `src/core/argos_buffer_pool.*`, `argos_checksum.*`, `argos_icmp.*`.  
**Integración:** módulos hoja; no todos están conectados al pipeline de paquetes en vivo.

## 1. BufferPool

### Propósito y layout

`argos::memory::BufferPool` ofrece almacenamiento fijo y acotado para paquetes/reensamblado. El constructor valida dimensiones no nulas, alineación y overflow de multiplicación; reserva arena contigua, vector de slots libres, bytes de estado y contadores de generación de 64 bits. El tamaño de bloque es capacidad útil; padding de alineación es interno.

### Contrato acquire/release

- `acquire()` bloquea el pool, toma slot libre, incrementa generación y devuelve `BufferHandle{data,index,generation}`.
- Agotamiento devuelve handle vacío; no debe crear fallback ilimitado.
- `release()` valida índice, puntero exacto, estado asignado y generación.
- Releases stale, duplicados, foreign o interior se rechazan.
- Un slot se retira antes de permitir wrap de generación.
- El propietario debe detener/unir usuarios antes de destruir el pool.

### Concurrencia

La implementación usa mutex y free list O(1). Es thread-safe para operaciones documentadas, pero no es lock-free ni wait-free. Una pila lock-free requiere reclamación de memoria correcta; tagged head por sí solo no basta.

## 2. Checksum

`argos::checksum` implementa checksum Internet one's-complement sobre octetos en orden de red según RFC 1071. Conserva alineación entre spans y rellena el octeto impar final a la derecha.

La validación de transporte combina pseudo-header y bytes TCP/UDP con el campo checksum tratado como cero. Valida familia, protocolo, bytes reservados y longitud; valida TCP data offset y UDP length.

### Offload y política

- `Offloaded` solo cuando metadata del backend declara offload explícitamente.
- Metadata desconocida no prueba offload; validar en software.
- UDP checksum cero: NotPresent en IPv4 (RFC 768).
- UDP/IPv6 requiere checksum por defecto (RFC 8200); cero se rechaza salvo excepción de túnel acotada y explícita bajo RFC 6935/6936.
- TCP checksum obligatorio (RFC 9293).
- Checksum detecta corrupción accidental; no es autenticación criptográfica.

### Responsabilidad del caller

Cabecera IPv4 exactamente IHL bytes; validación TCP/UDP recibe segmento/datagrama completo y pseudo-header correcto. Parsing IPv6/jumbogram es responsabilidad caller. No validar fragmento TCP parcial como segmento completo. Offload NIC puede alterar campos capturados.

## 3. Módulo ICMP

`argos_icmp` es parser/clasificador independiente. El engine aún no lo integra a eventos normalizados. Mantener parsing acotado, distinguir ICMPv4/v6, validar longitud mínima y no tratar payload echo como contenido de aplicación confiable.

## 4. Pruebas

Suites fuente cubren bounds/alignment/exhaustion, handles stale/invalid, accounting y reuse concurrente; vectores RFC 1071, IPv4, TCP y política UDP zero-checksum; y casos parser ICMP.

Pruebas fuente no son evidencia de ejecución. Comandos:

```sh
cmake -S . -B build -DARGOS_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

ASan/UBSan y TSan deben ejecutarse en builds separados. Registrar compilador, SO, flags, SHA, comando, exit code y logs.

## Estado

BufferPool, checksum e ICMP siguen siendo módulos hoja. CI nativo no acredita soak local HP OMEN. Integración checksum/ICMP con datagramas/eventos y BufferPool con IP/TCP siguen pendientes.

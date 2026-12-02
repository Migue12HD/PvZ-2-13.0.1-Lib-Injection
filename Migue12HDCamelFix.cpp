// ====================================================================================
// Migue12HDCamelFix.cpp
// Arreglo del minijuego de camellos (Antiguo Egipto) para PvZ2 13.0.1, arm64.
// Portado desde el hook original de la 9.6 (hkCamelZombieFunc). SOLO camellos.
//
// CREDITOS
//   Hook original para la 9.6 (hkCamelZombieFunc, SpawnFromGround y cmmFunc) creado por: Fga721.
//   Port y restauracion en la 13.0: Migue12HD.
//
// AGRADECIMIENTOS
//   Agradecimientos a Fga721: Sin su ayuda esto no hubiese sido posible, 
//   así que muchas gracias Fga721 :)
//
// QUE ARREGLA
//   En la 9.6 el juego tenia una funcion del camello que buscaba dos objetos por nombre
//   y usaba el resultado sin comprobar si era nulo (00c18dc4, offset 0xB18DC4).
//   El hook original la reemplazaba entera. En la 13.0 esa funcion tiene pareja confirmada:
//       9.6  00c18dc4 (0xB18DC4)  <->  13.0  01652f34 (0x1552F34)
//   Coinciden: firma (this, posicion, bool), busqueda por el nombre de this+8, llamada a un
//   metodo de otro objeto con (posicion, bool), y llamada final a la version de la clase padre.
//   Ademas el metodo esta en la posicion +0x1C8 (9.6) y +0x1E0 (13.0): la misma diferencia
//   de 0x18 que el metodo que llama (tres metodos nuevos en las clases base).
//
// QUE HACE EL HOOK (igual que el hook original de la 9.6)
//   No llama a la funcion original. Hace que el camello suba con SpawnFromGround:
//   guarda el retraso, coloca al zombi y entra en el estado 18 (ZS_CAMELTOUCH_WaitingToRise).
//
// DIFERENCIAS CON EL CODIGO ORIGINAL DE LA 9.6 (y por que)
//   1) Offsets de la 13.0 (offset = direccion de Ghidra - 0x100000).
//   2) En vez de reescribir SpawnFromGround, se llama a la del propio juego (13.0: 01656014).
//      Hace exactamente lo mismo que la reescritura original (guardar el retraso, llamar al
//      metodo virtual +0x68 con la posicion y entrar en el estado 0x12), pero asi no dependemos
//      de la estructura recreada ni del orden de las funciones virtuales de la clase.
//      En la 13.0 el retraso es un float en +0x464 (en la 9.6 estaba en +0x460).
//   3) cmmFunc (0xAC4638) NO se porta: no tiene pareja confirmada en la 13.0. En la 9.6 solo
//      escribia un byte en zombi+0x98 (con el bit bajo del puntero de posicion, es decir, 0).
//   4) Antes de instalar el hook se comprueba que el offset de SpawnFromGround apunta a la
//      instruccion esperada de la 13.0. Si no coincide NO se engancha nada y se avisa en el log,
//      para no tocar memoria equivocada.
//
// SI SIGUE FALLANDO
//   El hook se salta toda la funcion original. En la 13.0 esa funcion empieza con una parte
//   nueva: si el byte this+0x459 es 0, llama al metodo virtual +0x198. Es el primer sospechoso
//   si el nivel arranca pero el minijuego se comporta raro.
//
// LOG: busca "[CamelFix]" en logcat.
// ====================================================================================

#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <unistd.h>
#include <stdint.h>

#include "Logging.h"
#include "MemUtils.h"

// ------------------------------------------------------------------------------------
// Offsets 13.0 (los que recibe Migue12HDHookFunction / Migue12HDGetActualOffset)
// ------------------------------------------------------------------------------------
static constexpr uintptr_t OFF_CAMEL_FUNC        = 0x1552F34;  // Ghidra 01652f34  (pareja de 0xB18DC4)
static constexpr uintptr_t OFF_SPAWN_FROM_GROUND = 0x1556014;  // Ghidra 01656014  (pareja de 0xB1BE04)

// Primera instruccion de SpawnFromGround en la 13.0: stp x29,x30,[sp,#-0x20]!  (bytes fd 7b be a9)
static constexpr uint32_t SPAWN_FIRST_INSN = 0xA9BE7BFD;

// ------------------------------------------------------------------------------------
// SpawnFromGround del juego (13.0): x0 = zombi, x1 = posicion (vector de 3 floats), s0 = retraso
// ------------------------------------------------------------------------------------
typedef void (*SpawnFromGroundFn)(void* self, void* groundPos, float delay);
static SpawnFromGroundFn gSpawnFromGround = nullptr;

// Aqui el framework guarda la funcion original. NO se llama (igual que en el hook original).
uint64_t oCamelZombieFunc = 0;

// ------------------------------------------------------------------------------------
// Hook de la funcion del camello: (a1 = zombi, a2 = posicion, a3 = bool/retraso)
// ------------------------------------------------------------------------------------
void hkCamelZombieFunc(int64_t a1, int64_t a2, char a3)
{
    static bool logged = false;
    if (!logged)
    {
        logged = true;
        LOGI("[CamelFix] hook activo: los camellos suben con SpawnFromGround");
    }

    gSpawnFromGround(reinterpret_cast<void*>(a1),
                     reinterpret_cast<void*>(a2),
                     static_cast<float>(a3));
}

// ------------------------------------------------------------------------------------
// Arranque
// ------------------------------------------------------------------------------------
__attribute__((constructor))
static void libMigue12HDCamelFix_main()
{
    uintptr_t spawnAddr = (uintptr_t)Migue12HDGetActualOffset(OFF_SPAWN_FROM_GROUND);

    // base de libPVZ2 no resuelta: no tocamos nada
    if (spawnAddr <= OFF_SPAWN_FROM_GROUND)
    {
        LOGI("[CamelFix] ERROR: no se pudo resolver la base de libPVZ2. No se instala el hook.");
        return;
    }

    // el offset debe apuntar al inicio de SpawnFromGround de la 13.0
    if (*reinterpret_cast<const uint32_t*>(spawnAddr) != SPAWN_FIRST_INSN)
    {
        LOGI("[CamelFix] ERROR: el offset de SpawnFromGround no coincide con la 13.0 esperada. No se instala el hook.");
        return;
    }

    gSpawnFromGround = reinterpret_cast<SpawnFromGroundFn>(spawnAddr);

    Migue12HDHookFunction(OFF_CAMEL_FUNC, (void*)hkCamelZombieFunc, (void**)&oCamelZombieFunc);

    LOGI("[CamelFix] hook instalado");
}

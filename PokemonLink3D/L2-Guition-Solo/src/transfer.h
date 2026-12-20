#pragma once
#include "inventory.h"
namespace plbox {
enum class Result { Done, Empty, Duplicate, Full, Invalid, WriteFailed, SourceFailed };
inline const char* message(Result r){
 switch(r){
 case Result::Done: return "Destino verificado";
 case Result::Empty: return "Origen vacio";
 case Result::Duplicate: return "Ya existe en destino. Origen intacto";
 case Result::Full: return "Caja llena. Origen intacto";
 case Result::Invalid: return "Datos invalidos. Operacion cancelada";
 case Result::WriteFailed: return "Revisa destino. Origen intacto";
 default: return "Destino OK. Comprueba ambas cajas";
 }
}
// Distinct banks only. A backend returns true only after a verified readback.
inline Result transfer(Box& src, Box& dst, int from, bool move){
 if(&src==&dst || from<0 || from>=SLOTS || !valid(src.state)||!valid(dst.state))
   return Result::Invalid;
 const Record& item=src.state.slots[from];
 if(!item.len)return Result::Empty;
 uint32_t crc=crc32(item.pk,item.len);
 const char* result=dst.put(item.pk,item.len);
 if(!strcmp(result,"OK DUPLICATE"))return Result::Duplicate;
 if(!strcmp(result,"ERR FULL"))return Result::Full;
 if(strcmp(result,"OK STORED")||dst.slot<0)return Result::WriteFailed;
 const Record& copy=dst.state.slots[dst.slot];
 if(copy.len!=item.len || memcmp(copy.pk,item.pk,item.len))return Result::WriteFailed;
 if(move && strcmp(src.remove(from,crc),"OK SENT_SIM"))return Result::SourceFailed;
 return Result::Done;
}
}

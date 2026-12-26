#include "easi/component/LuaMap.h"

#include <string>

#ifdef EASI_USE_LUA
extern "C" {
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
}
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <ostream>
#include <stdexcept>

#ifdef EASI_LUA_LMATHX
extern "C" int luaopen_mathx(lua_State* L);

// Lua changes a lot between the different versions, hence we need quite some ifdefs here
namespace {

static void loadLmathx(lua_State* L) {
#if LUA_VERSION_NUM < 502
  lua_pushcfunction(L, luaopen_mathx);
  lua_pushliteral(L, "mathx");
  lua_call(L, 1, 0);
#else
  luaL_requiref(L, "mathx", luaopen_mathx, 1);
  lua_pop(L, 1);
#endif
}

static std::string loadCodeLmathX() {
  // cf. example code for mathx: for Lua 5.3 and upwards, we need to supplement the math table.
  // (for 5.2 and lower, that's done automatically)
#if LUA_VERSION_NUM < 503
  return "";
#else
  return "for fname,fval in pairs(mathx) do math[fname] = fval end;\n";
#endif
  return "";
}

} // namespace
#else
namespace {
static void loadLmathx(lua_State* L) {}

static std::string loadCodeLmathX() { return ""; }
} // namespace
#endif

namespace easi {

lua_State* LuaMap::takeState() {
  {
    const std::lock_guard<std::mutex> lock(idleStatesMutex);
    if (!idleStates.empty()) {
      auto* luaState = idleStates.back();
      idleStates.pop_back();
      return luaState;
    }
  }

  auto* luaState = luaL_newstate();
  luaL_openlibs(luaState);

  loadLmathx(luaState);

  const auto status = luaL_dostring(luaState, function.data());
  if (status != 0) {
    std::cerr << "Couldn't load script: " << lua_tostring(luaState, -1);
    std::abort();
  }
  return luaState;
}

void LuaMap::giveBackState(lua_State* luaState) {
  const std::lock_guard<std::mutex> lock(idleStatesMutex);
  idleStates.push_back(luaState);
}

void LuaMap::executeLuaFunction(const Matrix<double>& x, Matrix<double>& y) {
  const int numInputs = idxToInputName.size();
  const int numOutputs = idxToOutputName.size();

#ifdef _OPENMP
#pragma omp parallel
#endif
  {
    auto* luaState = takeState();

    // Save stack size
    const auto bottom = lua_gettop(luaState);

    // The function, the names of its inputs and outputs, and the table with its input stay on the
    // stack for all points: no point needs to look up a name, or a table of its own.
    luaL_checkstack(luaState, numInputs + numOutputs + LUA_MINSTACK, "too many inputs or outputs");
    lua_getglobal(luaState, "f");
    const auto functionIdx = lua_gettop(luaState);
    for (const auto& name : idxToInputName) {
      lua_pushstring(luaState, name.data());
    }
    for (const auto& name : idxToOutputName) {
      lua_pushstring(luaState, name.data());
    }
    const auto inputNameIdx = functionIdx + 1;
    const auto outputNameIdx = inputNameIdx + numInputs;
    lua_createtable(luaState, numInputs, numInputs);
    const auto inputIdx = lua_gettop(luaState);

#ifdef _OPENMP
#pragma omp for
#endif
    for (unsigned row = 0; row < y.rows(); ++row) {
      // Fill the input: x holds coordinates
      for (int i = 0; i < numInputs; ++i) {
        // Support x[1] indexing
        lua_pushnumber(luaState, x(row, i));
        lua_rawseti(luaState, inputIdx, i + 1);

        // Support x["x"] indexing
        lua_pushvalue(luaState, inputNameIdx + i);
        lua_pushnumber(luaState, x(row, i));
        lua_rawset(luaState, inputIdx);
      }

      // Push function and arguments to stack
      lua_pushvalue(luaState, functionIdx);
      lua_pushvalue(luaState, inputIdx);
      if (lua_pcall(luaState, 1, 1, 0) != 0) {
        std::cerr << "Error running function f " << lua_tostring(luaState, -1)
                  << " :::: f given by: " << function << std::endl;
        std::abort();
      }

      for (int col = 0; col < numOutputs; ++col) {
        lua_pushvalue(luaState, outputNameIdx + col);
        lua_gettable(luaState, -2);
        if (!lua_isnumber(luaState, -1)) {
          std::cerr << "Tried key " << idxToOutputName[col] << " but it did not return a number."
                    << std::endl;
          std::abort();
        }
        y(row, col) = lua_tonumber(luaState, -1);
        lua_pop(luaState, 1);
      }

      // Reset stack size to value before function call
      // This should avoid stack overflows
      lua_settop(luaState, inputIdx);
    }

    lua_settop(luaState, bottom);
    giveBackState(luaState);
  }
}

Matrix<double> LuaMap::map(Matrix<double>& x) {

  assert(x.cols() == dimDomain());

  Matrix<double> y(x.rows(), dimCodomain());
  executeLuaFunction(x, y);
  return y;
}

void LuaMap::setMap(const std::set<std::string>& in,
                    const std::set<std::string>& out,
                    const std::string& newFunction) {
  setIn(in);
  setOut(out);
  function = loadCodeLmathX() + newFunction;
  for (const auto& i : in) {
    idxToInputName.push_back(i);
  }
  for (const auto& o : out) {
    idxToOutputName.push_back(o);
  }
}

LuaMap::~LuaMap() {
  for (auto* luaState : idleStates) {
    lua_close(luaState);
  }
}

} // namespace easi
#endif // EASI_USE_LUA

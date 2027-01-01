Maps
====

A map allows to map vectors from :math:`\mathbb{R}^m` to :math:`\mathbb{R}^n`.

ConstantMap
-----------

Assigns a constant value, independent of position.

.. code-block:: YAML

    !ConstantMap
    map:
      <dimension>: <double>
      <dimension>: <double>
    ...

:Domain:
  *inherited*
:Codomain:
  keys in map
:Example:
  `0_constant <https://github.com/SeisSol/easi/blob/master/examples/0_constant.yaml>`_

IdentityMap
-----------

Does nothing in particular (same as !Any).

.. code-block:: YAML

    !IdentityMap

:Domain:
  *inherited*
:Codomain:
  *domain*

AffineMap
---------

Implements the affine mapping :math:`y=Ax+t`.

.. code-block:: YAML

    !AffineMap
    matrix:
      <dimension>: [<double>, <double>, ...]
      <dimension>: [<double>, <double>, ...]
      ...
    translation:
      <dimension>: <double>
      <dimension>: <double>
      ...

:Domain:
  *inherited*
:Codomain:
  keys of matrix / translation
:Example:
  Say we have a row in matrix which reads "p: [a,b,c]", and a
  corresponding row in translation "p: d".
  Furthermore, assume rho, mu, and lambda are the input dimensions.
  Then :math:`p = a\cdot\lambda + b\cdot\mu + c\cdot\rho + d.`

  `3_layered_linear <https://github.com/SeisSol/easi/blob/master/examples/3_layered_linear.yaml>`_


By convention, the input dimensions are ordered lexicographically
(according to the ASCII code, i.e. first 0-9, then A-Z, and then a-z),
hence the first entry in a matrix row corresponds to the the first input
dimension in lexicographical order.

PolynomialMap
-------------

Assigns a value using a polynomial for every parameter.

.. code-block:: YAML

    !PolynomialMap
    map:
      #             x^n,      ...,        x,        1
      <dimension>: [<double>, ..., <double>, <double>]
      <dimension>: [<double>, ..., <double>, <double>]
      ...

:Domain:
  *inherited* but may only be a one dimension
:Codomain:
  keys in map
:Example:
  `62_landers <https://github.com/SeisSol/easi/blob/master/examples/62_landers.yaml#L35>`_

FunctionMap
-----------

Implements a mapping described by an ImpalaJIT function;
that is a function supporting all C math functions, floating point operations, if-else, and return.
Local variables are also supported.

Only enabled if Lua is compiled in – internally, Impala is transpiled to Lua.
(NOTE: ImpalaJIT as dependency is only required for easi below version 1.5.0)

.. code-block:: YAML

    !FunctionMap
    map:
      <dimension>: <function_body>
      <dimension>: |
        <long_function_body>
      ...

:Domain:
  *inherited*
:Codomain:
  keys in map
:Example:
  Input dimensions are x,y,z. Then "p: return x \* y \* z;"
  yields :math:`p = x \cdot y \cdot z`.
  (Note: Don't forget the return statement.)

  `5_function <https://github.com/SeisSol/easi/blob/master/examples/5_function.yaml>`_

The <function_body> must an be ImpalaJIT function (without surrounding curly braces).
The function gets passed all input dimensions automatically.

**Known limitations (due to the ImpalaJIT syntax):**

- No comments (// or /\* \*/)
- No exponential notation (use pow(10.,3.) instead of 1e3)
- No 'else if' (use else { if () {}}).

LuaMap
------

A Lua function. Useful for nonlinear computations.

The function needs to be called ``f`` and accept a single input parameter.
This input parameter will contain all input variables in a dictionary.
The output variables are defined by the extra ``returns`` field.

The dictionary is reused: easi replaces the input variables in it before each call.
So the function should neither keep it for a later call, nor add entries to it.

.. code-block:: YAML

    !LuaMap
    returns: [outvar1, ..., outvarN]
    function: |
      function f(coords)
        # use like e.g. coords["x"], coords["y"], coords["z"]

        # code

        return {
          "outvar1": value1,
          ...
          "outvarN": valueN,
        }
      end function

:Domain:
  *inherited*
:Codomain:
  given in ``returns``
:Example:
  Given input dimensions are x,y,z. Same example as for the ``FunctionMap``.

  .. code-block:: YAML

    !LuaMap
    returns: [p]
    function: |
      function f(x)
        -- alternative: "p": x["x"] * x["y"] * x["z"]
        return {
          "p": x.x * x.y * x.z,
        }
      end function

  Will return :math:`p = x \cdot y \cdot z`.

ASAGI
-----

Looks up values using ASAGI.
If the value is out of bounds, the match will fail.

.. code-block:: YAML

    !ASAGI
    file: <string>
    parameters: [<parameter>,<parameter>,...]
    var: <string>
    interpolation: (nearest|linear|cubic)

:Domain:
  *inherited*
:Codomain:
  keys in parameters
:Example:
  `101_asagi <https://github.com/SeisSol/easi/blob/master/examples/101_asagi.yaml>`_
:file:
  Path to a NetCDF file that is compatible with ASAGI
:parameters:
  Parameters supplied by ASAGI in order of appearance in
  the NetCDF file
:var:
  The NetCDF variable which holds the data (default: data)
:interpolation:
  Interpolation scheme, see :ref:`grid-interpolation` (default: linear)

SCECFile
--------

Looks up fault parameters in SCEC stress file (as in
http://scecdata.usc.edu/cvws/download/tpv16/TPV16\_17\_Description\_v03.pdf).

.. code-block:: YAML

    !SCECFile
    file: <string>
    interpolation: (nearest|linear|cubic)

:Domain:
  *inherited*, must be 2D
:Codomain:
  cohesion, d\_c, forced\_rupture\_time, mu\_d, mu\_s, s\_dip, s\_normal, s\_strike
:Example:
  `example <https://github.com/SeisSol/easi/blob/master/examples/f_16_scec.yaml#L8>`_
:file:
  Path to a SCEC stress file
:interpolation:
  Interpolation scheme, see :ref:`grid-interpolation` (default: linear)

.. _grid-interpolation:

Grid interpolation
------------------

Components that read from a Cartesian grid (ASAGI and SCECFile)
share the same set of interpolation schemes. All of them are separable, that is, the multi-dimensional interpolant is the tensor product of
one-dimensional interpolants.

.. list-table::
   :header-rows: 1

   * - ``interpolation``
     - Stencil per axis
     - Accuracy
     - Smoothness
     - Reproduces exactly
   * - ``nearest``
     - 1
     - :math:`O(h)`
     - discontinuous
     - constants
   * - ``linear``
     - 2
     - :math:`O(h^2)`
     - continuous
     - polynomials of degree 1
   * - ``cubic``
     - 4
     - :math:`O(h^3)`
     - continuously differentiable
     - polynomials of degree 2

``cubic`` is Keys' cubic convolution with :math:`a = -1/2`, also known as the
Catmull-Rom kernel. Like ``linear`` it is interpolating, i.e. it reproduces the
sampled values at the grid points exactly, but unlike ``linear`` its first
derivative is continuous. This matters wherever the interpolated field enters a
computation that is sensitive to kinks, for example fault friction parameters.

Grid points with different distances
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The grid points of an ``!ASAGI`` file may have different distances along an axis,
e.g. become coarser with depth, as long as their coordinates ascend or descend.
``nearest`` then takes the closest grid point, and ``linear`` interpolates between
the two neighbours. ``cubic`` takes the derivative at a grid point from the
parabola through this point and its two neighbours, which is Keys' scheme if the
distances are the same. The properties in the table above hold here, too, with the
largest distance for :math:`h`.

This needs an ASAGI that reads all coordinates of a file (one that defines
``ASAGI_HAS_COORDINATES`` in ``asagi.h``). An older one only uses the first and the
last coordinate, and places the others at equal distances in between.

Choosing a scheme
^^^^^^^^^^^^^^^^^

``nearest`` is the only correct choice for data that is not continuous by
nature, such as group or region identifiers. Averaging two identifiers is
meaningless.

``cubic`` is not bound-preserving. Across a sharp material contrast it
overshoots by roughly 7% of the jump height, so an interpolated value may leave
the range of the surrounding samples. For quantities that must stay positive,
such as density or wave speeds, and for models with strong contrasts such as
sediment basins or the Moho, prefer ``linear``. The overshoot is larger where the
grid points are further apart next to the contrast than across it: 20% of the jump
height if the distance is twice as large there, and 60% if it is five times as large.

``cubic`` reads 4 grid points per axis instead of 2, i.e. 64 instead of 8
points in three dimensions. Since query points are usually clustered, easi
caches the most recently fetched stencil per thread, so the cost is paid per
grid cell rather than per query point.

Boundary layer
^^^^^^^^^^^^^^

Where the full stencil would reach outside the grid, easi falls back to linear
interpolation in the affected axis only, keeping the full order along the
remaining axes. easi never extrapolates and never reads outside the grid.
Consequently, a grid with fewer than four points along an axis behaves exactly
like ``linear`` along that axis.

Query points outside the grid are clamped onto the boundary. Note that the
``!ASAGI`` component rejects such points before interpolation, so this only
affects components without a bounding box check.

EvalModel
---------

Provides values by evaluating another easi tree.

Functionally equivalent to defining a temporary variable.

.. code-block:: YAML

    !EvalModel
    parameters: [<parameter>,<parameter>,...]
    model: <component>
    ... # specify easi tree
    components: <component>
    ... # components receive output of model as input

:Domain:
  *inherited*
:Codomain:
  keys of parameters
:Example:
  `120_initial_stress <https://github.com/SeisSol/easi/blob/9e93f35fbacc950d00534643c59a64dff306a381/examples/120_initial_stress.yaml#L19>`__:
  [b\_xx, b\_yy, b\_zz, b\_xy, b\_yz, b\_xz] are defined through the
  component "!STRESS\_STR\_DIP\_SLIP\_AM", which depends itself on several
  parameters (mu\_d, mu\_s, etc). One of these parameter "strike" is set
  to vary spatially through an "!AffineMap". "!EvalModel" allows to
  evaluate this intermediate variable before executing the
  "!STRESS\_STR\_DIP\_SLIP\_AM" component.

OptimalStress
-------------

This function allows computing the stress which would result in faulting
in the rake direction on the optimally oriented plane defined by strike
and dip angles (this can be only a virtual plane if such optimal
orientation does not correspond to any segment of the fault system). The
principal stress magnitudes are prescribed by the relative prestress
ratio R (where :math:`R=1/(1+S)`), the effective confining stress
(effectiveConfiningStress :math:`= Tr(sii)/3`) and the stress shape ratio
:math:`s2ratio = (s_2-s_3)/(s_1-s_3)`, where :math:`s_1>s_2>s_3` are the principal stress
magnitudes, following the procedure described in Ulrich et al.
(2019), methods section 'Initial Stress'. To prescribe R, static and dynamic friction
(mu\_s and mu\_d) as well as cohesion are required.

.. code-block:: YAML

        components: !OptimalStress
          constants:
            mu_d:      <double>
            mu_s:      <double>
            strike:    <double>
            dip:       <double>
            rake:      <double>
            cohesion:  <double>
            s2ratio:   <double>
            R:         <double>
            effectiveConfiningStress: <double>

:Domain:
  *inherited*
:Codomain:
  stress components (s\_xx, s\_yy, s\_zz, s\_xy, s\_yz, and s\_xz)

AndersonianStress
-----------------

This function allows computing Andersonian stresses (for which one principal axis of the stress tensor is vertical).

The principal stress orientations are defined by SH_max (measured from North, positive eastwards), the direction of maximum horizontal compressive stress.

S_v defines which of the principal stresses :math:`s_i` is vertical where :math:`s_1>s_2>s_3`.
S_v = 1, 2 or 3 should be used if the vertical principal stress is the maximum, intermediate or minimum compressive stress.
Assuming mu_d=0.6, S_v = 1 favours normal faulting on a 60° dipping fault plane striking SH_max,
S_v = 2 favours strike-slip faulting on a vertical fault plane making an angle of 30° with SH_max and
S_v = 3 favours reverse faulting on a 30° dipping fault plane striking SH_max.

The principal stress magnitudes are prescribed by the relative fault strength S (related to the relative prestress ratio R by :math:`R=1/(1+S)`),
the vertical stress sig_zz and the stress shape ratio
:math:`s2ratio = (s_2-s_3)/(s_1-s_3)`, where :math:`s_1>s_2>s_3` are the principal stress
magnitudes, following the procedure described in Ulrich et al.
(2019), methods section 'Initial Stress'. To prescribe S, static and dynamic friction
(mu\_s and mu\_d) as well as cohesion are required.



.. code-block:: YAML

        components: !AndersonianStress
          constants:
            mu_d:      <double>
            mu_s:      <double>
            SH_max:    <double>
            S_v:       <int (1,2 or 3)>
            cohesion:  <double>
            s2ratio:   <double>
            S:         <double>
            sig_zz:    <double>

:Domain:
  *inherited*
:Codomain:
  stress components (s\_xx, s\_yy, s\_zz, s\_xy, s\_yz, and s\_xz)



STRESS\_STR\_DIP\_SLIP\_AM (deprecated)
---------------------------------------

This routine is now replaced by the more complete and exact
'OptimalStress' routine. It is nevertheless preserved in the code for
being able to run the exact setup we use for the Sumatra SC paper (Uphoff
et al., 2017). It is mostly similar with the 'OptimalStress' routine,
but instead of a rake parameter, the direction of slip can only be pure
strike-slip and pure dip-slip faulting (depending on the parameter
DipSlipFaulting). In this routine the s\_zz component of the stress
tensor is prescribed (and not the confining stress tr(sii)/3) as in
'OptimalStress'.

.. code-block:: YAML

        components: !STRESS_STR_DIP_SLIP_AM
          constants:
            mu_d:      <double>
            mu_s:      <double>
            strike:    <double>
            dip:       <double>
            DipSlipFaulting: <double> (0 or 1)
            cohesion:  <double>
            s2ratio:   <double>

:Domain:
  *inherited*
:Codomain:
  stress components (s\_xx, s\_yy, s\_zz, s\_xy, s\_yz, and s\_xz)
:Example:
  `120_initial_stress <https://github.com/SeisSol/easi/blob/9e93f35fbacc950d00534643c59a64dff306a381/examples/120_initial_stress.yaml#L44>`__

SpecialMap
----------

Evaluates application-defined functions.

.. code-block:: YAML

    !<registered-name>
    constants:
      <parameter>: <double>
      <parameter>: <double>
      ...

:Domain:
  *inherited* without constant parameters
:Codomain:
  user-defined
:Example:
  We want to create a function which takes three input parameters
  and supplies two output parameters:

  .. code-block:: cpp

    #include "easi/util/MagicStruct.h"

    struct Special {
      struct in {
        double i1, i2, i3;
      };
      in i;

      struct out {
        double o1, o2;
      };
      out o;

      inline void evaluate() {
          o.o1 = exp(i.i1) + i.i2;
          o.o2 = i.i3 * o.o1;
      }
    };

    SELF_AWARE_STRUCT(Special::in, i1, i2, i3)
    SELF_AWARE_STRUCT(Special::out, o1, o2)

  Register this file with the parser:

  .. code-block:: cpp

    easi::YAMLParser parser(3);
    parser.registerSpecial<Special>("!Special");

  And use it in the following way, e.g.:

  .. code-block:: yaml

    !Special
    constants:
      i2: 3.0

  The domain of !Special is now i1, i3 and the codomain is o1, o2.
  i2 is constant and has the value 3.

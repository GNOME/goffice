/*
 * Documentation for those functions where inline documentation is
 * not appropriate, either because the source code was imported
 * from elsewhere or because it's basically a copy of documentation
 * for a symbol for another number system.
 */


// --- BEGIN AUTO-GENERATED DOCUMENTATION MARKER ---

/**
 * go_accumulator_addD: (skip)
 * @acc: accumulator
 * @x: value to add
 **/

/**
 * go_accumulator_add_quadD: (skip)
 * @acc: accumulator
 * @x: value to add
 **/

/**
 * go_accumulator_add_quadl: (skip)
 * @acc: accumulator
 * @x: value to add
 **/

/**
 * go_accumulator_addl: (skip)
 * @acc: accumulator
 * @x: value to add
 **/

/**
 * go_accumulator_clearD: (skip)
 * @acc: accumulator
 **/

/**
 * go_accumulator_clearl: (skip)
 * @acc: accumulator
 **/

/**
 * go_accumulator_endD: (skip)
 * @state: (transfer full) (nullable): state to restore
 **/

/**
 * go_accumulator_endl: (skip)
 * @state: (transfer full) (nullable): state to restore
 **/

/**
 * go_accumulator_freeD: (skip)
 * @acc: accumulator
 **/

/**
 * go_accumulator_freel: (skip)
 * @acc: accumulator
 **/

/**
 * go_accumulator_functionalD: (skip)
 **/

/**
 * go_accumulator_functionall: (skip)
 **/

/**
 * go_accumulator_newD: (skip)
 **/

/**
 * go_accumulator_newl: (skip)
 **/

/**
 * go_accumulator_startD: (skip)
 *
 * Returns: (transfer full) (nullable): previous state
 **/

/**
 * go_accumulator_startl: (skip)
 *
 * Returns: (transfer full) (nullable): previous state
 **/

/**
 * go_accumulator_valueD: (skip)
 * @acc: accumulator
 **/

/**
 * go_accumulator_valuel: (skip)
 * @acc: accumulator
 **/

/**
 * go_add_epsilonD:
 * @x: a number
 *
 * Returns: the next-larger representable value, except that zero and
 * infinites are returned unchanged.
 */

/**
 * go_add_epsilonl:
 * @x: a number
 *
 * Returns: the next-larger representable value, except that zero and
 * infinites are returned unchanged.
 */

/**
 * go_atan2piD:
 * @y: a number
 * @x: a number
 *
 * Returns: the polar angle of the point (@x,@y) in radians divided by Pi.
 * The result is a number between -1 and +1.
 */

/**
 * go_atan2pil:
 * @y: a number
 * @x: a number
 *
 * Returns: the polar angle of the point (@x,@y) in radians divided by Pi.
 * The result is a number between -1 and +1.
 */

/**
 * go_atanpiD:
 * @x: a number
 *
 * Returns: the arc tangent of @x in radians divided by Pi.  The result is a
 * number between -1 and +1.
 */

/**
 * go_atanpil:
 * @x: a number
 *
 * Returns: the arc tangent of @x in radians divided by Pi.  The result is a
 * number between -1 and +1.
 */

/**
 * go_complex_addD:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes @a plus @b.
 */

/**
 * go_complex_addl:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes @a plus @b.
 */

/**
 * go_complex_angleD:
 * @src: argument
 *
 * Returns: the complex argument
 */

/**
 * go_complex_angle_piD:
 * @src: argument
 *
 * Returns: the complex argument divided by pi
 */

/**
 * go_complex_angle_pil:
 * @src: argument
 *
 * Returns: the complex argument divided by pi
 */

/**
 * go_complex_anglel:
 * @src: argument
 *
 * Returns: the complex argument
 */

/**
 * go_complex_conjD:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex conjugate.
 */

/**
 * go_complex_conjl:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex conjugate.
 */

/**
 * go_complex_cosD:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex cosine function.
 */

/**
 * go_complex_cosl:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex cosine function.
 */

/**
 * go_complex_divD:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes @a divided by @b.
 */

/**
 * go_complex_divl:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes @a divided by @b.
 */

/**
 * go_complex_expD:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex exponential function.
 */

/**
 * go_complex_expl:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex exponential function.
 */

/**
 * go_complex_from_polarD:
 * @dst: (out): destination
 * @mod: modulus
 * @angle: argument.
 *
 * Initializes a complex number from polar coordinates.
 */

/**
 * go_complex_from_polar_piD:
 * @dst: (out): destination
 * @mod: modulus
 * @angle: argument divided by pi
 *
 * Initializes a complex number from polar coordinates, except that the
 * argument is divided by pi to ensure that important values can be
 * represented without rounding errors.
 */

/**
 * go_complex_from_polar_pil:
 * @dst: (out): destination
 * @mod: modulus
 * @angle: argument divided by pi
 *
 * Initializes a complex number from polar coordinates, except that the
 * argument is divided by pi to ensure that important values can be
 * represented without rounding errors.
 */

/**
 * go_complex_from_polarl:
 * @dst: (out): destination
 * @mod: modulus
 * @angle: argument.
 *
 * Initializes a complex number from polar coordinates.
 */

/**
 * go_complex_from_stringD:
 * @dst: (out): destination
 * @src: text to parse as a complex number
 * @imunit: (out) (type gchar): the imaginary unit used, typically 'i'
 *
 * Returns: zero if successful, non-zero otherwise
 */

/**
 * go_complex_from_stringl:
 * @dst: (out): destination
 * @src: text to parse as a complex number
 * @imunit: (out) (type gchar): the imaginary unit used, typically 'i'
 *
 * Returns: zero if successful, non-zero otherwise
 */

/**
 * go_complex_initD:
 * @dst: (out): destination
 * @re: real value
 * @im: imaginary value
 *
 * Initializes a complex number from real and imaginary parts.
 */

/**
 * go_complex_initl:
 * @dst: (out): destination
 * @re: real value
 * @im: imaginary value
 *
 * Initializes a complex number from real and imaginary parts.
 */

/**
 * go_complex_invalidD:
 * @dst: (out): destination
 *
 * Initializes a complex number with real and imaginary parts both NaN.
 */

/**
 * go_complex_invalid_pD:
 * @src: complex value
 *
 * Returns: %TRUE if the complex number is invalid, i.e., if either the
 * real or the imaginary component is not finite (NaN or infinite).
 */

/**
 * go_complex_invalid_pl:
 * @src: complex value
 *
 * Returns: %TRUE if the complex number is invalid, i.e., if either the
 * real or the imaginary component is not finite (NaN or infinite).
 */

/**
 * go_complex_invalidl:
 * @dst: (out): destination
 *
 * Initializes a complex number with real and imaginary parts both NaN.
 */

/**
 * go_complex_lnD:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex logarithm function's principal branch.
 */

/**
 * go_complex_lnl:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex logarithm function's principal branch.
 */

/**
 * go_complex_modD:
 * @src: argument
 *
 * Returns: the complex modulus.
 */

/**
 * go_complex_modl:
 * @src: argument
 *
 * Returns: the complex modulus.
 */

/**
 * go_complex_mulD:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes @a multiplied by @b.
 */

/**
 * go_complex_mull:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes @a multiplied by @b.
 */

/**
 * go_complex_powD:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes the complex power @a to the power of @b.
 */

/**
 * go_complex_powl:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes the complex power @a to the power of @b.
 */

/**
 * go_complex_powxD:
 * @dst: (out): destination
 * @e: (out) (optional): binary exponent of the result, or %NULL
 * @a: first argument
 * @b: second argument
 *
 * Computes the complex power @a to the power of @b.  If @e is not %NULL,
 * the result is @dst multiplied by 2 to the power @e, which allows results
 * that would overflow or underflow to be represented.  If @e is %NULL, the
 * result is stored in @dst directly, as for go_complex_pow().
 */

/**
 * go_complex_powxl:
 * @dst: (out): destination
 * @e: (out) (optional): binary exponent of the result, or %NULL
 * @a: first argument
 * @b: second argument
 *
 * Computes the complex power @a to the power of @b.  If @e is not %NULL,
 * the result is @dst multiplied by 2 to the power @e, which allows results
 * that would overflow or underflow to be represented.  If @e is %NULL, the
 * result is stored in @dst directly, as for go_complex_pow().
 */

/**
 * go_complex_realD:
 * @dst: (out): destination
 * @re: real value
 *
 * Initializes a complex number from a real value.
 */

/**
 * go_complex_real_pD:
 * @src: complex value
 *
 * Returns: %TRUE if the complex number has no imaginary component.
 */

/**
 * go_complex_real_pl:
 * @src: complex value
 *
 * Returns: %TRUE if the complex number has no imaginary component.
 */

/**
 * go_complex_reall:
 * @dst: (out): destination
 * @re: real value
 *
 * Initializes a complex number from a real value.
 */

/**
 * go_complex_scale_realD:
 * @dst: (inout): complex value
 * @f: scale
 *
 * Scales a complex number by a real scale.
 */

/**
 * go_complex_scale_reall:
 * @dst: (inout): complex value
 * @f: scale
 *
 * Scales a complex number by a real scale.
 */

/**
 * go_complex_sinD:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex sine function.
 */

/**
 * go_complex_sinl:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex sine function.
 */

/**
 * go_complex_sqrtD:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex square root.
 */

/**
 * go_complex_sqrtl:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex square root.
 */

/**
 * go_complex_subD:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes @a minus @b.
 */

/**
 * go_complex_subl:
 * @dst: (out): destination
 * @a: first argument
 * @b: second argument
 *
 * Computes @a minus @b.
 */

/**
 * go_complex_tanD:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex tangent function.
 */

/**
 * go_complex_tanl:
 * @dst: (out): destination
 * @src: argument
 *
 * Computes the complex tangent function.
 */

/**
 * go_complex_to_polarD:
 * @mod: (out): modulus
 * @angle: (out): argument.
 * @src: complex value
 *
 * Computes the polar coordinates of @src.
 */

/**
 * go_complex_to_polarl:
 * @mod: (out): modulus
 * @angle: (out): argument.
 * @src: complex value
 *
 * Computes the polar coordinates of @src.
 */

/**
 * go_complex_to_stringD:
 * @src: complex value
 * @reformat: printf format for real component
 * @imformat: printf format for imaginary component
 * @imunit: character unit for imaginary unit, typically 'i'
 *
 * Returns: (transfer full): formats a complex number
 */

/**
 * go_complex_to_stringl:
 * @src: complex value
 * @reformat: printf format for real component
 * @imformat: printf format for imaginary component
 * @imunit: character unit for imaginary unit, typically 'i'
 *
 * Returns: (transfer full): formats a complex number
 */

/**
 * go_complex_zero_pD:
 * @src: complex value
 *
 * Returns: %TRUE if the complex number is zero.
 */

/**
 * go_complex_zero_pl:
 * @src: complex value
 *
 * Returns: %TRUE if the complex number is zero.
 */

/**
 * go_cospiD:
 * @x: a number
 *
 * Returns: the cosine of Pi times @x, but with less error than doing the
 * multiplication outright.
 */

/**
 * go_cospil:
 * @x: a number
 *
 * Returns: the cosine of Pi times @x, but with less error than doing the
 * multiplication outright.
 */

/**
 * go_cotpiD:
 * @x: a number
 *
 * Returns: the cotangent of Pi times @x, but with less error than doing the
 * multiplication outright.
 */

/**
 * go_cotpil:
 * @x: a number
 *
 * Returns: the cotangent of Pi times @x, but with less error than doing the
 * multiplication outright.
 */

/**
 * go_cspline_destroyD:
 * @sp: a spline structure returned by go_cspline_init.
 *
 * Frees the spline structure when done.
 */

/**
 * go_cspline_destroyl:
 * @sp: a spline structure returned by go_cspline_init.
 *
 * Frees the spline structure when done.
 */

/**
 * go_cspline_get_derivD:
 * @sp: a spline structure returned by go_cspline_init.
 * @x: the value
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 *
 * Returns: the interpolated derivative at x, or 0 if an error occurred.
 */

/**
 * go_cspline_get_derivl:
 * @sp: a spline structure returned by go_cspline_init.
 * @x: the value
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 *
 * Returns: the interpolated derivative at x, or 0 if an error occurred.
 */

/**
 * go_cspline_get_derivsD:
 * @sp: a spline structure returned by go_cspline_init.
 * @x: a vector a values at which interpolation is requested.
 * @n: the number of interpolation requested.
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 * The x values must be sorted in increasing order.
 *
 * Returns: (array length=n) (transfer full): a newly allocated array of
 * the n interpolated derivatives which should be destroyed by a call to
 * g_free when not anymore needed, or %NULL if an error occurred.
 */

/**
 * go_cspline_get_derivsl:
 * @sp: a spline structure returned by go_cspline_init.
 * @x: a vector a values at which interpolation is requested.
 * @n: the number of interpolation requested.
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 * The x values must be sorted in increasing order.
 *
 * Returns: (array length=n) (transfer full): a newly allocated array of
 * the n interpolated derivatives which should be destroyed by a call to
 * g_free when not anymore needed, or %NULL if an error occurred.
 */

/**
 * go_cspline_get_integralsD: (skip)
 * @sp: a spline structure returned by go_cspline_init.
 * @x: a vector a values at which interpolation is requested.
 * @n: the number of interpolation requested.
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 * The x values must be sorted in increasing order.
 *
 * Returns: a newly allocated array of the n-1 integrals on the intervals
 * between two consecutive values stored in x, which should be destroyed
 * by a call to g_free when not anymore needed, or %NULL if an error
 * occurred.
 */

/**
 * go_cspline_get_integralsl: (skip)
 * @sp: a spline structure returned by go_cspline_init.
 * @x: a vector a values at which interpolation is requested.
 * @n: the number of interpolation requested.
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 * The x values must be sorted in increasing order.
 *
 * Returns: a newly allocated array of the n-1 integrals on the intervals
 * between two consecutive values stored in x, which should be destroyed
 * by a call to g_free when not anymore needed, or %NULL if an error
 * occurred.
 */

/**
 * go_cspline_get_valueD:
 * @sp: a spline structure returned by go_cspline_init.
 * @x: The value
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 *
 * Returns: the interpolated value for x, or 0 if an error occurred.
 */

/**
 * go_cspline_get_valuel:
 * @sp: a spline structure returned by go_cspline_init.
 * @x: The value
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 *
 * Returns: the interpolated value for x, or 0 if an error occurred.
 */

/**
 * go_cspline_get_valuesD:
 * @sp: a spline structure returned by go_cspline_init.
 * @x: a vector a values at which interpolation is requested.
 * @n: the number of interpolation requested.
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 * The x values must be sorted in increasing order.
 *
 * Returns: (array length=n) (transfer full): a newly allocated array of
 * interpolated values which should be destroyed by a call to g_free when
 * not anymore needed, or %NULL if an error occurred.
 */

/**
 * go_cspline_get_valuesl:
 * @sp: a spline structure returned by go_cspline_init.
 * @x: a vector a values at which interpolation is requested.
 * @n: the number of interpolation requested.
 *
 * sp must be a valid spline structure as returned by go_cspline_init.
 * The x values must be sorted in increasing order.
 *
 * Returns: (array length=n) (transfer full): a newly allocated array of
 * interpolated values which should be destroyed by a call to g_free when
 * not anymore needed, or %NULL if an error occurred.
 */

/**
 * go_cspline_initD: (skip)
 * @x: the x values
 * @y: the y values
 * @n: the number of x and y values
 * @limits: how the limits must be treated, four values are allowed:
 *     GO_CSPLINE_NATURAL: first and last second derivatives are 0.
 *     GO_CSPLINE_PARABOLIC: the curve will be a parabolic arc outside of the
 *       limits.
 *     GO_CSPLINE_CUBIC: the curve will be cubic outside of the limits; with
 *       fewer than four points this is treated as GO_CSPLINE_PARABOLIC.
 *     GO_CSPLINE_CLAMPED: the first and last derivatives are imposed.
 * @c0: the first derivative when using clamped splines, not used in the
 *      other limit types.
 * @cn: the first derivative when using clamped splines, not used in the
 *      other limit types.
 *
 * Creates a spline structure, and computes the coefficients associated with the
 * polynomials. The ith polynomial (between x[i-1] and x[i] is:
 * y(x) = y[i-1] + (c[i-1] + (b[i-1] + a[i] * (x - x[i-1])) * (x - x[i-1])) * (x - x[i-1])
 * where a[i-1], b[i-1], c[i-1], x[i-1] and y[i-1] are the corresponding
 * members of the new structure.
 *
 * Returns: a newly created GOCSpline instance which should be
 * destroyed by a call to go_cspline_destroy.
 */

/**
 * go_cspline_initl: (skip)
 * @x: the x values
 * @y: the y values
 * @n: the number of x and y values
 * @limits: how the limits must be treated, four values are allowed:
 *     GO_CSPLINE_NATURAL: first and last second derivatives are 0.
 *     GO_CSPLINE_PARABOLIC: the curve will be a parabolic arc outside of the
 *       limits.
 *     GO_CSPLINE_CUBIC: the curve will be cubic outside of the limits; with
 *       fewer than four points this is treated as GO_CSPLINE_PARABOLIC.
 *     GO_CSPLINE_CLAMPED: the first and last derivatives are imposed.
 * @c0: the first derivative when using clamped splines, not used in the
 *      other limit types.
 * @cn: the first derivative when using clamped splines, not used in the
 *      other limit types.
 *
 * Creates a spline structure, and computes the coefficients associated with the
 * polynomials. The ith polynomial (between x[i-1] and x[i] is:
 * y(x) = y[i-1] + (c[i-1] + (b[i-1] + a[i] * (x - x[i-1])) * (x - x[i-1])) * (x - x[i-1])
 * where a[i-1], b[i-1], c[i-1], x[i-1] and y[i-1] are the corresponding
 * members of the new structure.
 *
 * Returns: a newly created GOCSpline instance which should be
 * destroyed by a call to go_cspline_destroy.
 */

/**
 * go_dcauchyD:
 * @x: value at which to evaluate the density
 * @location: location parameter of the Cauchy distribution
 * @scale: scale parameter of the Cauchy distribution
 * @give_log: whether to return the logarithm of the result
 *
 * Computes the density of the Cauchy distribution at @x.
 *
 * Returns: the density, or its logarithm if @give_log is %TRUE.
 **/

/**
 * go_dcauchyl:
 * @x: value at which to evaluate the density
 * @location: location parameter of the Cauchy distribution
 * @scale: scale parameter of the Cauchy distribution
 * @give_log: whether to return the logarithm of the result
 *
 * Computes the density of the Cauchy distribution at @x.
 *
 * Returns: the density, or its logarithm if @give_log is %TRUE.
 **/

/**
 * go_distribution_get_cumulativeD:
 * @dist: #GODistribution
 * @x: value at which to evaluate the cumulative distribution function
 *
 * Returns: the cumulative probability of @dist at @x.
 **/

/**
 * go_distribution_get_cumulative_hazardD:
 * @dist: #GODistribution
 * @x: value at which to evaluate the cumulative hazard function
 *
 * Returns: the cumulative hazard of @dist at @x.
 **/

/**
 * go_distribution_get_cumulative_hazardl:
 * @dist: #GODistribution
 * @x: value at which to evaluate the cumulative hazard function
 *
 * Returns: the cumulative hazard of @dist at @x.
 **/

/**
 * go_distribution_get_cumulativel:
 * @dist: #GODistribution
 * @x: value at which to evaluate the cumulative distribution function
 *
 * Returns: the cumulative probability of @dist at @x.
 **/

/**
 * go_distribution_get_densityD:
 * @dist: #GODistribution
 * @x: value at which to evaluate the density
 *
 * Returns: the probability density of @dist at @x.
 **/

/**
 * go_distribution_get_densityl:
 * @dist: #GODistribution
 * @x: value at which to evaluate the density
 *
 * Returns: the probability density of @dist at @x.
 **/

/**
 * go_distribution_get_hazardD:
 * @dist: #GODistribution
 * @x: value at which to evaluate the hazard function
 *
 * Returns: the hazard function of @dist at @x.
 **/

/**
 * go_distribution_get_hazardl:
 * @dist: #GODistribution
 * @x: value at which to evaluate the hazard function
 *
 * Returns: the hazard function of @dist at @x.
 **/

/**
 * go_distribution_get_inverse_survivalD:
 * @dist: #GODistribution
 * @x: survival probability, between 0 and 1
 *
 * Returns: the value corresponding to survival probability @x in @dist.
 **/

/**
 * go_distribution_get_inverse_survivall:
 * @dist: #GODistribution
 * @x: survival probability, between 0 and 1
 *
 * Returns: the value corresponding to survival probability @x in @dist.
 **/

/**
 * go_distribution_get_ppfD:
 * @dist: #GODistribution
 * @x: probability
 *
 * Returns: the value corresponding to probability @x in @dist.
 **/

/**
 * go_distribution_get_ppfl:
 * @dist: #GODistribution
 * @x: probability
 *
 * Returns: the value corresponding to probability @x in @dist.
 **/

/**
 * go_distribution_get_survivalD:
 * @dist: #GODistribution
 * @x: value at which to evaluate the survival function
 *
 * Returns: the survival probability of @dist at @x.
 **/

/**
 * go_distribution_get_survivall:
 * @dist: #GODistribution
 * @x: value at which to evaluate the survival function
 *
 * Returns: the survival probability of @dist at @x.
 **/

/**
 * go_dlnormD:
 * @x: value at which to evaluate the density
 * @meanlog: mean of the logarithm of the variable
 * @sdlog: standard deviation of the logarithm of the variable
 * @give_log: whether to return the logarithm of the result
 *
 * Computes the density of the lognormal distribution at @x.
 *
 * Returns: the density, or its logarithm if @give_log is %TRUE.
 **/

/**
 * go_dlnorml:
 * @x: value at which to evaluate the density
 * @meanlog: mean of the logarithm of the variable
 * @sdlog: standard deviation of the logarithm of the variable
 * @give_log: whether to return the logarithm of the result
 *
 * Computes the density of the lognormal distribution at @x.
 *
 * Returns: the density, or its logarithm if @give_log is %TRUE.
 **/

/**
 * go_dnormD:
 * @x: value at which to evaluate the density
 * @mu: mean of the normal distribution
 * @sigma: standard deviation of the normal distribution
 * @give_log: whether to return the logarithm of the result
 *
 * Computes the density of the normal distribution with mean @mu and
 * standard deviation @sigma at @x.
 *
 * Returns: the density, or its logarithm if @give_log is %TRUE.
 **/

/**
 * go_dnorml:
 * @x: value at which to evaluate the density
 * @mu: mean of the normal distribution
 * @sigma: standard deviation of the normal distribution
 * @give_log: whether to return the logarithm of the result
 *
 * Computes the density of the normal distribution with mean @mu and
 * standard deviation @sigma at @x.
 *
 * Returns: the density, or its logarithm if @give_log is %TRUE.
 **/

/**
 * go_dweibullD:
 * @x: value at which to evaluate the density
 * @shape: shape parameter of the Weibull distribution
 * @scale: scale parameter of the Weibull distribution
 * @give_log: whether to return the logarithm of the result
 *
 * Computes the density of the Weibull distribution at @x.
 *
 * Returns: the density, or its logarithm if @give_log is %TRUE.
 **/

/**
 * go_dweibulll:
 * @x: value at which to evaluate the density
 * @shape: shape parameter of the Weibull distribution
 * @scale: scale parameter of the Weibull distribution
 * @give_log: whether to return the logarithm of the result
 *
 * Computes the density of the Weibull distribution at @x.
 *
 * Returns: the density, or its logarithm if @give_log is %TRUE.
 **/

/**
 * go_exponential_regressionD:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @affine: if %TRUE, a non-one multiplier is allowed
 * @res: (out): place for constant[0] and root1[1], root2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * Performs one-dimensional linear regressions on the input points.
 * Fits to "y = b * m1^x1 * ... * md^xd " or equivalently to
 * "log y = log b + x1 * log m1 + ... + xd * log md".
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_exponential_regression_as_logD:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @affine: if %TRUE, a non-one multiplier is allowed
 * @res: (out): place for constant[0] and root1[1], root2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * Performs one-dimensional linear regressions on the input points as
 * go_exponential_regression, but returns the logarithm of the coefficients instead
 * or the coefficients themselves.
 * Fits to "y = b * exp (m1*x1) * ... * exp (md*xd) " or equivalently to
 * "ln y = ln b + x1 * m1 + ... + xd * md".
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_exponential_regression_as_logl:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @affine: if %TRUE, a non-one multiplier is allowed
 * @res: (out): place for constant[0] and root1[1], root2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * Performs one-dimensional linear regressions on the input points as
 * go_exponential_regression, but returns the logarithm of the coefficients instead
 * or the coefficients themselves.
 * Fits to "y = b * exp (m1*x1) * ... * exp (md*xd) " or equivalently to
 * "ln y = ln b + x1 * m1 + ... + xd * md".
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_exponential_regressionl:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @affine: if %TRUE, a non-one multiplier is allowed
 * @res: (out): place for constant[0] and root1[1], root2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * Performs one-dimensional linear regressions on the input points.
 * Fits to "y = b * m1^x1 * ... * md^xd " or equivalently to
 * "log y = log b + x1 * log m1 + ... + xd * log md".
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_fake_ceilD:
 * @x: value to ceil
 *
 * Returns: the ceiling of @x, ie., the smallest integer that is not smaller
 * than @x.  However, this variant applies a 1 ulp grace interval for
 * values that are just a hair larger than an integer.
 */

/**
 * go_fake_ceill:
 * @x: value to ceil
 *
 * Returns: the ceiling of @x, ie., the smallest integer that is not smaller
 * than @x.  However, this variant applies a 1 ulp grace interval for
 * values that are just a hair larger than an integer.
 */

/**
 * go_fake_floorD:
 * @x: value to floor
 *
 * Returns: the floor of @x, ie., the largest integer that is not larger
 * than @x.  However, this variant applies a 1 ulp grace interval for
 * values that are just a hair less than an integer.
 */

/**
 * go_fake_floorl:
 * @x: value to floor
 *
 * Returns: the floor of @x, ie., the largest integer that is not larger
 * than @x.  However, this variant applies a 1 ulp grace interval for
 * values that are just a hair less than an integer.
 */

/**
 * go_fake_roundD:
 * @x: value to round
 *
 * Returns: @x rounded of to nearest integer.  However, this variant applies
 * a 1 ulp grace interval for values that are just a hair less than a
 * helf-integer.
 */

/**
 * go_fake_roundl:
 * @x: value to round
 *
 * Returns: @x rounded of to nearest integer.  However, this variant applies
 * a 1 ulp grace interval for values that are just a hair less than a
 * helf-integer.
 */

/**
 * go_fake_truncD:
 * @x: value to truncate
 *
 * Returns: @x rounded of to nearest integer in the direction of zero.
 * However, this variant applies a 1 ulp grace interval for values that
 * are just a hair less than away from an integer.
 */

/**
 * go_fake_truncl:
 * @x: value to truncate
 *
 * Returns: @x rounded of to nearest integer in the direction of zero.
 * However, this variant applies a 1 ulp grace interval for values that
 * are just a hair less than away from an integer.
 */

/**
 * go_finiteD:
 * @x: a number
 *
 * Tests whether @x is finite.
 *
 * Returns: non-zero if @x is finite, zero otherwise.
 */

/**
 * go_finitel:
 * @x: a number
 *
 * Tests whether @x is finite.
 *
 * Returns: non-zero if @x is finite, zero otherwise.
 */

/**
 * go_format_specializeD:
 * @fmt: the format to specialize
 * @val: the value to use
 * @type: the type of value; 'F' for numeric, 'B' for boolean, 'S' for string.
 * @inhibit_minus: (out): set to %TRUE if the format dictates that a minus
 * should be inhibited when rendering negative values.
 *
 * Returns: (transfer none): @fmt format, presumably a conditional format,
 * specialized to @value of @type.
 */

/**
 * go_format_specializel:
 * @fmt: the format to specialize
 * @val: the value to use
 * @type: the type of value; 'F' for numeric, 'B' for boolean, 'S' for string.
 * @inhibit_minus: (out): set to %TRUE if the format dictates that a minus
 * should be inhibited when rendering negative values.
 *
 * Returns: (transfer none): @fmt format, presumably a conditional format,
 * specialized to @value of @type.
 */

/**
 * go_format_valueD:
 * @fmt: a #GOFormat
 * @val: value to format
 *
 * Converts @val into a string using format specified by @fmt.
 *
 * Returns: (transfer full): formatted value.
 **/

/**
 * go_format_value_gstringD:
 * @layout: Optional PangoLayout, probably preseeded with font attribute.
 * @str: a GString to store (not append!) the resulting string in.
 * @measure: (scope call): Function to measure width of string/layout.
 * @metrics: Font metrics corresponding to @measure.
 * @fmt: #GOFormat
 * @val: floating-point value.  Must be finite.
 * @type: a format character
 * @sval: a string to append to @str after @val
 * @go_color: a color to render
 * @col_width: intended max width of layout in pango units.  -1 means
 *             no restriction.
 * @date_conv: #GODateConventions
 * @unicode_minus: Use unicode minuses, not hyphens.
 *
 * Render a floating-point value into @layout in such a way that the
 * layouting width does not needlessly exceed @col_width.  Optionally
 * use unicode minus instead of hyphen.
 * Returns: a #GOFormatNumberError
 **/

/**
 * go_format_value_gstringl:
 * @layout: Optional PangoLayout, probably preseeded with font attribute.
 * @str: a GString to store (not append!) the resulting string in.
 * @measure: (scope call): Function to measure width of string/layout.
 * @metrics: Font metrics corresponding to @measure.
 * @fmt: #GOFormat
 * @val: floating-point value.  Must be finite.
 * @type: a format character
 * @sval: a string to append to @str after @val
 * @go_color: a color to render
 * @col_width: intended max width of layout in pango units.  -1 means
 *             no restriction.
 * @date_conv: #GODateConventions
 * @unicode_minus: Use unicode minuses, not hyphens.
 *
 * Render a floating-point value into @layout in such a way that the
 * layouting width does not needlessly exceed @col_width.  Optionally
 * use unicode minus instead of hyphen.
 * Returns: a #GOFormatNumberError
 **/

/**
 * go_format_valuel:
 * @fmt: a #GOFormat
 * @val: value to format
 *
 * Converts @val into a string using format specified by @fmt.
 *
 * Returns: (transfer full): formatted value.
 **/

/**
 * go_fourier_fftD: (skip)
 * @in: the input values
 * @n: the number of values; must be a power of two
 * @skip: the distance between consecutive input values
 * @fourier: location for the newly allocated result, an @n-element
 * array to be freed with g_free
 * @inverse: whether to compute the inverse transform
 *
 * Performs a fast Fourier transform of @n values read from @in with
 * stride @skip.  The forward and the inverse transform are both scaled
 * by 1/@n.
 *
 * @n must be a positive power of two.  For any other value a critical is
 * logged and @fourier is left untouched.
 **/

/**
 * go_fourier_fftl: (skip)
 * @in: the input values
 * @n: the number of values; must be a power of two
 * @skip: the distance between consecutive input values
 * @fourier: location for the newly allocated result, an @n-element
 * array to be freed with g_free
 * @inverse: whether to compute the inverse transform
 *
 * Performs a fast Fourier transform of @n values read from @in with
 * stride @skip.  The forward and the inverse transform are both scaled
 * by 1/@n.
 *
 * @n must be a positive power of two.  For any other value a critical is
 * logged and @fourier is left untouched.
 **/

/**
 * go_linear_regressionD:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors.
 * @ys: y-vector.  (Dependent data.)
 * @n: number of data points.
 * @affine: if true, a non-zero constant is allowed.
 * @res: (out): place for constant[0] and slope1[1], slope2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * Performs multi-dimensional linear regressions on the input points.
 * Fits to "y = b + a1 * x1 + ... ad * xd".
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_linear_regression_leverageD:
 * @A: regression matrix with @m rows and @n columns
 * @d: (out): location to store the leverages
 * @m: number of data points
 * @n: number of columns in @A
 *
 * Computes the diagonal of A * (A^T A)^-1 * A^T for the full-rank
 * matrix @A.
 *
 * Returns: a #GORegressionResult indicating success or the failure mode.
 **/

/**
 * go_linear_regression_leveragel:
 * @A: regression matrix with @m rows and @n columns
 * @d: (out): location to store the leverages
 * @m: number of data points
 * @n: number of columns in @A
 *
 * Computes the diagonal of A * (A^T A)^-1 * A^T for the full-rank
 * matrix @A.
 *
 * Returns: a #GORegressionResult indicating success or the failure mode.
 **/

/**
 * go_linear_regressionl:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors.
 * @ys: y-vector.  (Dependent data.)
 * @n: number of data points.
 * @affine: if true, a non-zero constant is allowed.
 * @res: (out): place for constant[0] and slope1[1], slope2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * Performs multi-dimensional linear regressions on the input points.
 * Fits to "y = b + a1 * x1 + ... ad * xd".
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_linear_solveD:
 * @A: coefficient matrix
 * @b: right-hand-side vector
 * @n: order of @A
 * @res: (out): location to store the solution
 *
 * Solves @A x = @b for a vector of length @n.
 *
 * Returns: a #GORegressionResult indicating success or the failure mode.
 **/

/**
 * go_linear_solve_multipleD:
 * @A: coefficient matrix
 * @B: (inout): right-hand sides, replaced by the solutions
 * @n: order of @A
 * @bn: number of right-hand sides
 *
 * Solves AX=B for the n-by-@bn matrix @B.  The solutions are stored
 * back into @B.
 *
 * Returns: a #GORegressionResult indicating success or the failure mode.
 **/

/**
 * go_linear_solve_multiplel:
 * @A: coefficient matrix
 * @B: (inout): right-hand sides, replaced by the solutions
 * @n: order of @A
 * @bn: number of right-hand sides
 *
 * Solves AX=B for the n-by-@bn matrix @B.  The solutions are stored
 * back into @B.
 *
 * Returns: a #GORegressionResult indicating success or the failure mode.
 **/

/**
 * go_linear_solvel:
 * @A: coefficient matrix
 * @b: right-hand-side vector
 * @n: order of @A
 * @res: (out): location to store the solution
 *
 * Solves @A x = @b for a vector of length @n.
 *
 * Returns: a #GORegressionResult indicating success or the failure mode.
 **/

/**
 * go_log10D:
 * @x: argument
 *
 * Returns: the base-10 logarithm of @x.
 */

/**
 * go_log10l:
 * @x: argument
 *
 * Returns: the base-10 logarithm of @x.
 */

/**
 * go_logarithmic_fitD:
 * @xs: x-vector (i.e. independent data)
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @res: (out): place for sign[0], a[1], b[2], c[3], and sum of squared residuals[4].
 *
 * Performs a two-dimensional non-linear fitting on the input points.
 * Fits to "y = a + b * ln (sign * (x - c))", with sign in {-1, +1}.
 * The graph is a logarithmic curve moved horizontally by c and possibly
 * mirrored across the y-axis (if sign = -1).
 *
 * Fits c (and sign) by iterative trials, but seems to be fast enough even
 * for automatic recomputation.
 *
 * Adapts c until a local minimum of squared residuals is reached. For each
 * new c tried out the corresponding a and b are calculated by linear
 * regression. If no local minimum is found, an error is returned. If there
 * is more than one local minimum, the one found is not necessarily the
 * smallest (i.e., there might be cases in which the returned fit is not the
 * best possible). If the shape of the point cloud is to different from
 * ``logarithmic'', either sign can not be determined (error returned) or no
 * local minimum will be found.
 *
 * (Requires: at least 3 different x values, at least 3 different y values.)
 *
 * Returns: #GORegressionResult as above.
 */

/**
 * go_logarithmic_fitl:
 * @xs: x-vector (i.e. independent data)
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @res: (out): place for sign[0], a[1], b[2], c[3], and sum of squared residuals[4].
 *
 * Performs a two-dimensional non-linear fitting on the input points.
 * Fits to "y = a + b * ln (sign * (x - c))", with sign in {-1, +1}.
 * The graph is a logarithmic curve moved horizontally by c and possibly
 * mirrored across the y-axis (if sign = -1).
 *
 * Fits c (and sign) by iterative trials, but seems to be fast enough even
 * for automatic recomputation.
 *
 * Adapts c until a local minimum of squared residuals is reached. For each
 * new c tried out the corresponding a and b are calculated by linear
 * regression. If no local minimum is found, an error is returned. If there
 * is more than one local minimum, the one found is not necessarily the
 * smallest (i.e., there might be cases in which the returned fit is not the
 * best possible). If the shape of the point cloud is to different from
 * ``logarithmic'', either sign can not be determined (error returned) or no
 * local minimum will be found.
 *
 * (Requires: at least 3 different x values, at least 3 different y values.)
 *
 * Returns: #GORegressionResult as above.
 */

/**
 * go_logarithmic_regressionD:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @affine: if %TRUE, a non-zero constant is allowed
 * @res: (out): place for constant[0] and factor1[1], factor2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * This is almost a copy of linear_regression and produces multi-dimensional
 * linear regressions on the input points after transforming xss to ln(xss).
 * Fits to "y = b + a1 * z1 + ... ad * zd" with "zi = ln (xi)".
 * Problems with arrays in the calling function: see comment to
 * gnumeric_linest, which is also valid for gnumeric_logreg.
 *
 * (Errors: less than two points, all points on a vertical line, non-positive x data.)
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_logarithmic_regressionl:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @affine: if %TRUE, a non-zero constant is allowed
 * @res: (out): place for constant[0] and factor1[1], factor2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * This is almost a copy of linear_regression and produces multi-dimensional
 * linear regressions on the input points after transforming xss to ln(xss).
 * Fits to "y = b + a1 * z1 + ... ad * zd" with "zi = ln (xi)".
 * Problems with arrays in the calling function: see comment to
 * gnumeric_linest, which is also valid for gnumeric_logreg.
 *
 * (Errors: less than two points, all points on a vertical line, non-positive x data.)
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_matrix_determinantD:
 * @A: square matrix
 * @n: order of @A
 *
 * Returns: the determinant of @A.
 **/

/**
 * go_matrix_determinantl:
 * @A: square matrix
 * @n: order of @A
 *
 * Returns: the determinant of @A.
 **/

/**
 * go_matrix_invertD:
 * @A: (inout): square matrix to invert
 * @n: order of @A
 *
 * Replaces @A with its inverse.  On failure @A is left unchanged.
 *
 * Returns: %TRUE if @A was inverted, %FALSE otherwise.
 **/

/**
 * go_matrix_invertl:
 * @A: (inout): square matrix to invert
 * @n: order of @A
 *
 * Replaces @A with its inverse.  On failure @A is left unchanged.
 *
 * Returns: %TRUE if @A was inverted, %FALSE otherwise.
 **/

/**
 * go_matrix_pseudo_inverseD:
 * @A: matrix with @m rows and @n columns
 * @m: number of rows in @A
 * @n: number of columns in @A
 * @threshold: threshold for treating singular values as zero
 * @B: (out): location to store the pseudo-inverse
 *
 * Computes the Moore-Penrose pseudo-inverse of @A and stores the
 * n-by-@m result in @B.  This is defined even when A^T A is not
 * invertible.  @B must have room for @n rows and @m columns.
 *
 * Properties:
 *
 *     A  A+ A  = A
 *     A+ A  A+ = A+
 *     (A A+)^T = A A+
 *     (A+ A)^T = A+ A
 *
 * assuming @threshold is zero and there are no rounding errors.
 **/

/**
 * go_matrix_pseudo_inversel:
 * @A: matrix with @m rows and @n columns
 * @m: number of rows in @A
 * @n: number of columns in @A
 * @threshold: threshold for treating singular values as zero
 * @B: (out): location to store the pseudo-inverse
 *
 * Computes the Moore-Penrose pseudo-inverse of @A and stores the
 * n-by-@m result in @B.  This is defined even when A^T A is not
 * invertible.  @B must have room for @n rows and @m columns.
 *
 * Properties:
 *
 *     A  A+ A  = A
 *     A+ A  A+ = A+
 *     (A A+)^T = A A+
 *     (A+ A)^T = A+ A
 *
 * assuming @threshold is zero and there are no rounding errors.
 **/

/**
 * go_non_linear_regressionD:
 * @f: (scope call): the model function
 * @xvals: independent values.
 * @par: (inout): initial model parameters, replaced by the fitted values.
 * @yvals: dependent values.
 * @sigmas: (nullable): standard deviations for the dependent values.
 * @x_dim: number of data points.
 * @p_dim: number of parameters.
 * @chi: (out): location to store the Chi Squared of the final result.
 * This value is not very meaningful without @sigmas.
 * @errors: (out): location to store the approximated standard deviation
 * for each parameter.
 *
 * SYNOPSIS:
 *   result = non_linear_regression (f, xvals, par, yvals, sigmas,
 *                                   x_dim, p_dim, &chi, errors)
 * Non linear regression.
 * Returns: the results of the non-linear regression from the given initial
 * values.
 * The resulting parameters are placed back into @par.
 *
 * WARNING: this implementation is highly dubious and probably does not
 * work.  It has been observed to return parameters that fit the data no
 * better than the initial guess, and the reported @chi may be from a
 * rejected trial step.  It has no callers in goffice or gnumeric.
 *
 * Deprecated: 0.10.63: highly dubious and probably does not work.
 **/

/**
 * go_non_linear_regressionl:
 * @f: (scope call): the model function
 * @xvals: independent values.
 * @par: (inout): initial model parameters, replaced by the fitted values.
 * @yvals: dependent values.
 * @sigmas: (nullable): standard deviations for the dependent values.
 * @x_dim: number of data points.
 * @p_dim: number of parameters.
 * @chi: (out): location to store the Chi Squared of the final result.
 * This value is not very meaningful without @sigmas.
 * @errors: (out): location to store the approximated standard deviation
 * for each parameter.
 *
 * SYNOPSIS:
 *   result = non_linear_regression (f, xvals, par, yvals, sigmas,
 *                                   x_dim, p_dim, &chi, errors)
 * Non linear regression.
 * Returns: the results of the non-linear regression from the given initial
 * values.
 * The resulting parameters are placed back into @par.
 *
 * WARNING: this implementation is highly dubious and probably does not
 * work.  It has been observed to return parameters that fit the data no
 * better than the initial guess, and the reported @chi may be from a
 * rejected trial step.  It has no callers in goffice or gnumeric.
 *
 * Deprecated: 0.10.63: highly dubious and probably does not work.
 **/

/**
 * go_pcauchyD:
 * @x: value at which to evaluate the cumulative distribution function
 * @location: location parameter of the Cauchy distribution
 * @scale: scale parameter of the Cauchy distribution
 * @lower_tail: whether to return the lower tail probability
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the cumulative probability of the Cauchy distribution at @x.
 *
 * Returns: the lower or upper tail probability, or its logarithm if
 * @log_p is %TRUE.
 **/

/**
 * go_pcauchyl:
 * @x: value at which to evaluate the cumulative distribution function
 * @location: location parameter of the Cauchy distribution
 * @scale: scale parameter of the Cauchy distribution
 * @lower_tail: whether to return the lower tail probability
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the cumulative probability of the Cauchy distribution at @x.
 *
 * Returns: the lower or upper tail probability, or its logarithm if
 * @log_p is %TRUE.
 **/

/**
 * go_plnormD:
 * @x: value at which to evaluate the cumulative distribution function
 * @logmean: mean of the logarithm of the variable
 * @logsd: standard deviation of the logarithm of the variable
 * @lower_tail: whether to return the lower tail probability
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the cumulative probability of the lognormal distribution at @x.
 *
 * Returns: the lower or upper tail probability, or its logarithm if
 * @log_p is %TRUE.
 **/

/**
 * go_plnorml:
 * @x: value at which to evaluate the cumulative distribution function
 * @logmean: mean of the logarithm of the variable
 * @logsd: standard deviation of the logarithm of the variable
 * @lower_tail: whether to return the lower tail probability
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the cumulative probability of the lognormal distribution at @x.
 *
 * Returns: the lower or upper tail probability, or its logarithm if
 * @log_p is %TRUE.
 **/

/**
 * go_pnormD:
 * @x: value at which to evaluate the cumulative distribution function
 * @mu: mean of the normal distribution
 * @sigma: standard deviation of the normal distribution
 * @lower_tail: whether to return the lower tail probability
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the cumulative probability of the normal distribution with
 * mean @mu and standard deviation @sigma at @x.
 *
 * Returns: the lower or upper tail probability, or its logarithm if
 * @log_p is %TRUE.
 **/

/**
 * go_pnorm_bothD:
 * @x: value at which to evaluate the cumulative distribution function
 * @cum: (out): location to store the lower tail probability
 * @ccum: (out): location to store the upper tail probability
 * @i_tail: tail to compute: 0 for lower, 1 for upper, 2 for both
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the normal distribution tail probabilities at @x. If @i_tail
 * is 2, both @cum and @ccum are filled; otherwise only the requested
 * tail is meaningful.
 **/

/**
 * go_pnorm_bothl:
 * @x: value at which to evaluate the cumulative distribution function
 * @cum: (out): location to store the lower tail probability
 * @ccum: (out): location to store the upper tail probability
 * @i_tail: tail to compute: 0 for lower, 1 for upper, 2 for both
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the normal distribution tail probabilities at @x. If @i_tail
 * is 2, both @cum and @ccum are filled; otherwise only the requested
 * tail is meaningful.
 **/

/**
 * go_pnorml:
 * @x: value at which to evaluate the cumulative distribution function
 * @mu: mean of the normal distribution
 * @sigma: standard deviation of the normal distribution
 * @lower_tail: whether to return the lower tail probability
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the cumulative probability of the normal distribution with
 * mean @mu and standard deviation @sigma at @x.
 *
 * Returns: the lower or upper tail probability, or its logarithm if
 * @log_p is %TRUE.
 **/

/**
 * go_pow10D:
 * @n: exponent
 *
 * Computes 10 to the power of @n.  This is fast and accurate (under the
 * reasonable assumption that the compiler is accurate).
 */

/**
 * go_pow10l:
 * @n: exponent
 *
 * Computes 10 to the power of @n.  This is fast and accurate (under the
 * reasonable assumption that the compiler is accurate).
 */

/**
 * go_pow2D:
 * @n: exponent
 *
 * Computes 2 to the power of @n.  This is fast and accurate.
 */

/**
 * go_pow2l:
 * @n: exponent
 *
 * Computes 2 to the power of @n.  This is fast and accurate.
 */

/**
 * go_powD:
 * @x: base
 * @y: exponent
 *
 * Like pow, but with extra effort for @x==10.
 *
 * Returns: @x^@y.
 */

/**
 * go_power_regressionD:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @affine: if %TRUE, a non-one multiplier is allowed
 * @res: (out): place for constant[0] and root1[1], root2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * Performs one-dimensional linear regressions on the input points.
 * Fits to "y = b * x1^m1 * ... * xd^md " or equivalently to
 * "log y = log b + m1 * log x1 + ... + md * log xd".
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_power_regressionl:
 * @xss: x-vectors (i.e. independent data)
 * @dim: number of x-vectors
 * @ys: y-vector (dependent data)
 * @n: number of data points
 * @affine: if %TRUE, a non-one multiplier is allowed
 * @res: (out): place for constant[0] and root1[1], root2[2],... There will be dim+1 results.
 * @stat_: (out) (optional): storage for additional results.
 *
 * Performs one-dimensional linear regressions on the input points.
 * Fits to "y = b * x1^m1 * ... * xd^md " or equivalently to
 * "log y = log b + m1 * log x1 + ... + md * log xd".
 *
 * Returns: #GORegressionResult as above.
 **/

/**
 * go_powl:
 * @x: base
 * @y: exponent
 *
 * Like pow, but with extra effort for @x==10.
 *
 * Returns: @x^@y.
 */

/**
 * go_pweibullD:
 * @x: value at which to evaluate the cumulative distribution function
 * @shape: shape parameter of the Weibull distribution
 * @scale: scale parameter of the Weibull distribution
 * @lower_tail: whether to return the lower tail probability
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the cumulative probability of the Weibull distribution at @x.
 *
 * Returns: the lower or upper tail probability, or its logarithm if
 * @log_p is %TRUE.
 **/

/**
 * go_pweibulll:
 * @x: value at which to evaluate the cumulative distribution function
 * @shape: shape parameter of the Weibull distribution
 * @scale: scale parameter of the Weibull distribution
 * @lower_tail: whether to return the lower tail probability
 * @log_p: whether to use logarithmic probabilities
 *
 * Computes the cumulative probability of the Weibull distribution at @x.
 *
 * Returns: the lower or upper tail probability, or its logarithm if
 * @log_p is %TRUE.
 **/

/**
 * go_qcauchyD:
 * @p: probability
 * @location: location parameter of the Cauchy distribution
 * @scale: scale parameter of the Cauchy distribution
 * @lower_tail: whether @p is a lower tail probability
 * @log_p: whether @p is given as a logarithm
 *
 * Computes the quantile of the Cauchy distribution for probability @p.
 *
 * Returns: the value corresponding to @p.
 **/

/**
 * go_qcauchyl:
 * @p: probability
 * @location: location parameter of the Cauchy distribution
 * @scale: scale parameter of the Cauchy distribution
 * @lower_tail: whether @p is a lower tail probability
 * @log_p: whether @p is given as a logarithm
 *
 * Computes the quantile of the Cauchy distribution for probability @p.
 *
 * Returns: the value corresponding to @p.
 **/

/**
 * go_qlnormD:
 * @p: probability
 * @logmean: mean of the logarithm of the variable
 * @logsd: standard deviation of the logarithm of the variable
 * @lower_tail: whether @p is a lower tail probability
 * @log_p: whether @p is given as a logarithm
 *
 * Computes the quantile of the lognormal distribution for probability @p.
 *
 * Returns: the value corresponding to @p.
 **/

/**
 * go_qlnorml:
 * @p: probability
 * @logmean: mean of the logarithm of the variable
 * @logsd: standard deviation of the logarithm of the variable
 * @lower_tail: whether @p is a lower tail probability
 * @log_p: whether @p is given as a logarithm
 *
 * Computes the quantile of the lognormal distribution for probability @p.
 *
 * Returns: the value corresponding to @p.
 **/

/**
 * go_qnormD:
 * @p: probability
 * @mu: mean of the normal distribution
 * @sigma: standard deviation of the normal distribution
 * @lower_tail: whether @p is a lower tail probability
 * @log_p: whether @p is given as a logarithm
 *
 * Computes the quantile of the normal distribution with mean @mu and
 * standard deviation @sigma for probability @p.
 *
 * Returns: the normal deviate corresponding to @p.
 **/

/**
 * go_qnorml:
 * @p: probability
 * @mu: mean of the normal distribution
 * @sigma: standard deviation of the normal distribution
 * @lower_tail: whether @p is a lower tail probability
 * @log_p: whether @p is given as a logarithm
 *
 * Computes the quantile of the normal distribution with mean @mu and
 * standard deviation @sigma for probability @p.
 *
 * Returns: the normal deviate corresponding to @p.
 **/

/**
 * go_quad_absD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the absolute value of @a, storing the result in @res.
 **/

/**
 * go_quad_absl:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the absolute value of @a, storing the result in @res.
 **/

/**
 * go_quad_acosD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the arc cosine of @a, storing the result in @res.
 **/

/**
 * go_quad_acosl:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the arc cosine of @a, storing the result in @res.
 **/

/**
 * go_quad_addD:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function adds @a and @b, storing the result in @res.
 **/

/**
 * go_quad_addl:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function adds @a and @b, storing the result in @res.
 **/

/**
 * go_quad_asinD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the arc sine of @a, storing the result in @res.
 **/

/**
 * go_quad_asinl:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the arc sine of @a, storing the result in @res.
 **/

/**
 * go_quad_atan2D:
 * @res: (out): result location
 * @y: quad-precision value
 * @x: quad-precision value
 *
 * This function computes polar angle coordinate of the point (@x,@y), storing
 * the result in @res.
 **/

/**
 * go_quad_atan2l:
 * @res: (out): result location
 * @y: quad-precision value
 * @x: quad-precision value
 *
 * This function computes polar angle coordinate of the point (@x,@y), storing
 * the result in @res.
 **/

/**
 * go_quad_atan2piD:
 * @res: (out): result location
 * @y: quad-precision value
 * @x: quad-precision value
 *
 * This function computes polar angle coordinate of the point (@x,@y) divided
 * by pi, storing the result in @res.
 **/

/**
 * go_quad_atan2pil:
 * @res: (out): result location
 * @y: quad-precision value
 * @x: quad-precision value
 *
 * This function computes polar angle coordinate of the point (@x,@y) divided
 * by pi, storing the result in @res.
 **/

/**
 * go_quad_constant8D:
 * @res: (out): result location
 * @data: (array length=n): vector of digits
 * @base: base of vector's elements
 * @n: length of digit vector.
 * @scale: scaling value after interpreting digits
 *
 * This function interprets a vector of digits in a given base as a
 * quad-precision value.  It is mostly meant for internal use.
 **/

/**
 * go_quad_constant8l:
 * @res: (out): result location
 * @data: (array length=n): vector of digits
 * @base: base of vector's elements
 * @n: length of digit vector.
 * @scale: scaling value after interpreting digits
 *
 * This function interprets a vector of digits in a given base as a
 * quad-precision value.  It is mostly meant for internal use.
 **/

/**
 * go_quad_cosD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the cosine of @a, storing the result in @res.
 **/

/**
 * go_quad_cosl:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the cosine of @a, storing the result in @res.
 **/

/**
 * go_quad_cospiD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the cosine of @a times pi, storing the result in @res.
 * This is more accurate than actually doing the multiplication.
 **/

/**
 * go_quad_cospil:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the cosine of @a times pi, storing the result in @res.
 * This is more accurate than actually doing the multiplication.
 **/

/**
 * go_quad_divD:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function divides @a and @b, storing the result in @res.
 **/

/**
 * go_quad_divl:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function divides @a and @b, storing the result in @res.
 **/

/**
 * go_quad_dot_productD:
 * @res: (out): result location
 * @a: (array length=n): vector of quad-precision values
 * @b: (array length=n): vector of quad-precision values
 * @n: length of vectors.
 **/

/**
 * go_quad_dot_productl:
 * @res: (out): result location
 * @a: (array length=n): vector of quad-precision values
 * @b: (array length=n): vector of quad-precision values
 * @n: length of vectors.
 **/

/**
 * go_quad_endD:
 * @state: (transfer full): state pointer from go_quad_start.
 *
 * This ends a section of quad precision arithmetic.
 **/

/**
 * go_quad_endl:
 * @state: (transfer full): state pointer from go_quad_start.
 *
 * This ends a section of quad precision arithmetic.
 **/

/**
 * go_quad_expD:
 * @res: (out): result location
 * @expb: (out) (optional): power-of-base result scaling location
 * @a: quad-precision value
 *
 * This function computes the exponential function at @a, storing the result
 * in @res.  If the optional @expb is supplied, it is used to return a
 * power of radix by which the result should be scaled.  This is useful to
 * represent results much, much bigger than double precision can handle.
 **/

/**
 * go_quad_expl:
 * @res: (out): result location
 * @expb: (out) (optional): power-of-base result scaling location
 * @a: quad-precision value
 *
 * This function computes the exponential function at @a, storing the result
 * in @res.  If the optional @expb is supplied, it is used to return a
 * power of radix by which the result should be scaled.  This is useful to
 * represent results much, much bigger than double precision can handle.
 **/

/**
 * go_quad_expm1D:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the exponential function at @a with 1 subtracted,
 * storing the difference in @res.
 **/

/**
 * go_quad_expm1l:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the exponential function at @a with 1 subtracted,
 * storing the difference in @res.
 **/

/**
 * go_quad_floorD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function takes the floor of @a, storing the result in @res.
 **/

/**
 * go_quad_floorl:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function takes the floor of @a, storing the result in @res.
 **/

/**
 * go_quad_functionalD:
 *
 * Returns: %TRUE if #GOQuad arithmetic is supported and functional.
 **/

/**
 * go_quad_functionall:
 *
 * Returns: %TRUE if #GOQuad arithmetic is supported and functional.
 **/

/**
 * go_quad_hypotD:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function computes the square root of @a^2 plus @b^2, storing the
 * result in @res.
 **/

/**
 * go_quad_hypotl:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function computes the square root of @a^2 plus @b^2, storing the
 * result in @res.
 **/

/**
 * go_quad_initD:
 * @res: (out): result location
 * @h: a double precision value
 *
 * This stores the value @h in @res.  As an exception, this may be called
 * outside go_quad_start and go_quad_end sections.
 **/

/**
 * go_quad_initl:
 * @res: (out): result location
 * @h: a double precision value
 *
 * This stores the value @h in @res.  As an exception, this may be called
 * outside go_quad_start and go_quad_end sections.
 **/

/**
 * go_quad_logD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the natural logarithm at @a, storing the result
 * in @res.
 **/

/**
 * go_quad_logl:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the natural logarithm at @a, storing the result
 * in @res.
 **/

/**
 * go_quad_matrix_back_solveD:
 * @R: An upper triangular matrix.
 * @x: (out): Result vector.
 * @b: Input vector.
 * @allow_degenerate: If %TRUE, then degenerate dimensions are ignored other
 * than being given a zero result.  A degenerate dimension is one whose
 * diagonal entry is zero.
 *
 * Returns: %TRUE on error.
 *
 * This function solves the triangular system R*x=b.
 **/

/**
 * go_quad_matrix_back_solvel:
 * @R: An upper triangular matrix.
 * @x: (out): Result vector.
 * @b: Input vector.
 * @allow_degenerate: If %TRUE, then degenerate dimensions are ignored other
 * than being given a zero result.  A degenerate dimension is one whose
 * diagonal entry is zero.
 *
 * Returns: %TRUE on error.
 *
 * This function solves the triangular system R*x=b.
 **/

/**
 * go_quad_matrix_copyD:
 * @A: (out): Destination matrix.
 * @B: (transfer none): Source matrix.
 *
 * Copies B to A.
 **/

/**
 * go_quad_matrix_copyl:
 * @A: (out): Destination matrix.
 * @B: (transfer none): Source matrix.
 *
 * Copies B to A.
 **/

/**
 * go_quad_matrix_determinantD:
 * @A: #GOQuadMatrix
 * @res: (out): determinant
 *
 * Computes the determinant of @A and stores it in @res.
 **/

/**
 * go_quad_matrix_determinantl:
 * @A: #GOQuadMatrix
 * @res: (out): determinant
 *
 * Computes the determinant of @A and stores it in @res.
 **/

/**
 * go_quad_matrix_dumpD: (skip)
 * @A: #GOQuadMatrix
 * @fmt: format string for elements
 *
 * Dumps @A to stderr using @fmt.
 **/

/**
 * go_quad_matrix_dumpl: (skip)
 * @A: #GOQuadMatrix
 * @fmt: format string for elements
 *
 * Dumps @A to stderr using @fmt.
 **/

/**
 * go_quad_matrix_dupD: (skip)
 * @A: Matrix to duplicate
 *
 * Returns: a new matrix.
 **/

/**
 * go_quad_matrix_dupl: (skip)
 * @A: Matrix to duplicate
 *
 * Returns: a new matrix.
 **/

/**
 * go_quad_matrix_eigen_rangeD:
 * @A: Triangular matrix.
 * @emin: (out): Smallest absolute eigen value.
 * @emax: (out): Largest absolute eigen value.
 **/

/**
 * go_quad_matrix_eigen_rangel:
 * @A: Triangular matrix.
 * @emin: (out): Smallest absolute eigen value.
 * @emax: (out): Largest absolute eigen value.
 **/

/**
 * go_quad_matrix_freeD: (skip)
 * @A: (transfer full): #GOQuadMatrix to free
 *
 * Frees @A and its associated data.  %NULL is ignored.
 **/

/**
 * go_quad_matrix_freel: (skip)
 * @A: (transfer full): #GOQuadMatrix to free
 *
 * Frees @A and its associated data.  %NULL is ignored.
 **/

/**
 * go_quad_matrix_fwd_solveD:
 * @R: An upper triangular matrix.
 * @x: (out): Result vector.
 * @b: Input vector.
 * @allow_degenerate: If %TRUE, then degenerate dimensions are ignored other
 * than being given a zero result.  A degenerate dimension is one whose
 * diagonal entry is zero.
 *
 * Returns: %TRUE on error.
 *
 * This function solves the triangular system RT*x=b.
 **/

/**
 * go_quad_matrix_fwd_solvel:
 * @R: An upper triangular matrix.
 * @x: (out): Result vector.
 * @b: Input vector.
 * @allow_degenerate: If %TRUE, then degenerate dimensions are ignored other
 * than being given a zero result.  A degenerate dimension is one whose
 * diagonal entry is zero.
 *
 * Returns: %TRUE on error.
 *
 * This function solves the triangular system RT*x=b.
 **/

/**
 * go_quad_matrix_inverseD: (skip)
 * @A: Source matrix.
 * @threshold: condition number threshold.
 *
 * Returns: The inverse matrix of A.  If any eigenvalues divided by the largest
 * eigenvalue is less than or equal to the given threshold, %NULL is returned
 * indicating a matrix that cannot be inverted.  (Note: this doesn't actually
 * use the eigenvalues of A, but of A after an orthogonal transformation.)
 **/

/**
 * go_quad_matrix_inversel: (skip)
 * @A: Source matrix.
 * @threshold: condition number threshold.
 *
 * Returns: The inverse matrix of A.  If any eigenvalues divided by the largest
 * eigenvalue is less than or equal to the given threshold, %NULL is returned
 * indicating a matrix that cannot be inverted.  (Note: this doesn't actually
 * use the eigenvalues of A, but of A after an orthogonal transformation.)
 **/

/**
 * go_quad_matrix_multiplyD:
 * @C: (out): Destination matrix.
 * @A: Source matrix.
 * @B: Source matrix.
 *
 * Multiplies A*B and stores the result in C.
 **/

/**
 * go_quad_matrix_multiplyl:
 * @C: (out): Destination matrix.
 * @A: Source matrix.
 * @B: Source matrix.
 *
 * Multiplies A*B and stores the result in C.
 **/

/**
 * go_quad_matrix_newD: (skip)
 * @m: number of rows
 * @n: number of columns
 *
 * Returns: a new zero matrix.
 **/

/**
 * go_quad_matrix_newl: (skip)
 * @m: number of rows
 * @n: number of columns
 *
 * Returns: a new zero matrix.
 **/

/**
 * go_quad_matrix_pseudo_inverseD: (skip)
 * @A: An arbitrary matrix.
 * @threshold: condition number threshold.
 *
 * Returns: @A's pseudo-inverse, or %NULL if it cannot be computed.
 **/

/**
 * go_quad_matrix_pseudo_inversel: (skip)
 * @A: An arbitrary matrix.
 * @threshold: condition number threshold.
 *
 * Returns: @A's pseudo-inverse, or %NULL if it cannot be computed.
 **/

/**
 * go_quad_matrix_transposeD:
 * @A: (out): Destination matrix.
 * @B: (transfer none): Source matrix.
 *
 * Transposes B into A.  If @A and @B are the same square matrix, it is
 * transposed in place.
 **/

/**
 * go_quad_matrix_transposel:
 * @A: (out): Destination matrix.
 * @B: (transfer none): Source matrix.
 *
 * Transposes B into A.  If @A and @B are the same square matrix, it is
 * transposed in place.
 **/

/**
 * go_quad_mul12D:
 * @res: (out): result location
 * @x: double precision value
 * @y: double precision value
 *
 * This function multiplies @x and @y, storing the result in @res with full
 * quad precision.
 **/

/**
 * go_quad_mul12l:
 * @res: (out): result location
 * @x: double precision value
 * @y: double precision value
 *
 * This function multiplies @x and @y, storing the result in @res with full
 * quad precision.
 **/

/**
 * go_quad_mulD:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function multiplies @a and @b, storing the result in @res.
 **/

/**
 * go_quad_mull:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function multiplies @a and @b, storing the result in @res.
 **/

/**
 * go_quad_negateD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function negates @a and stores the result in @res.
 **/

/**
 * go_quad_negatel:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function negates @a and stores the result in @res.
 **/

/**
 * go_quad_powD:
 * @res: (out): result location
 * @expb: (out) (optional): power-of-base result scaling location
 * @x: quad-precision value
 * @y: quad-precision value
 *
 * This function computes @x to the power of @y, storing the result in @res.
 * If the optional @expb is supplied, it is used to return a power of radix
 * by which the result should be scaled.  Such scaling can be done with the
 * scalbn function, typically after combining multiple such terms.  This is
 * useful to represent results much, much bigger than double precision can
 * handle.
 **/

/**
 * go_quad_powl:
 * @res: (out): result location
 * @expb: (out) (optional): power-of-base result scaling location
 * @x: quad-precision value
 * @y: quad-precision value
 *
 * This function computes @x to the power of @y, storing the result in @res.
 * If the optional @expb is supplied, it is used to return a power of radix
 * by which the result should be scaled.  Such scaling can be done with the
 * scalbn function, typically after combining multiple such terms.  This is
 * useful to represent results much, much bigger than double precision can
 * handle.
 **/

/**
 * go_quad_qr_determinantD:
 * @qr: #GOQuadQR
 * @det: (out): determinant
 *
 * Computes the determinant of the original matrix from its QR
 * decomposition @qr and stores it in @det.
 **/

/**
 * go_quad_qr_determinantl:
 * @qr: #GOQuadQR
 * @det: (out): determinant
 *
 * Computes the determinant of the original matrix from its QR
 * decomposition @qr and stores it in @det.
 **/

/**
 * go_quad_qr_freeD: (skip)
 * @qr: (transfer full): #GOQuadQR to free
 *
 * Frees @qr and its associated data.
 **/

/**
 * go_quad_qr_freel: (skip)
 * @qr: (transfer full): #GOQuadQR to free
 *
 * Frees @qr and its associated data.
 **/

/**
 * go_quad_qr_mark_degenerateD: (skip)
 * @qr: A QR decomposition.
 * @i: a dimension
 *
 * Marks dimension i of the qr decomposition as degenerate.  In practice
 * this means setting the i-th eigenvalue of R to zero.
 **/

/**
 * go_quad_qr_mark_degeneratel: (skip)
 * @qr: A QR decomposition.
 * @i: a dimension
 *
 * Marks dimension i of the qr decomposition as degenerate.  In practice
 * this means setting the i-th eigenvalue of R to zero.
 **/

/**
 * go_quad_qr_multiply_qtD:
 * @qr: A QR decomposition.
 * @x: (inout): a vector.
 *
 * Replaces @x by Q^t * x
 **/

/**
 * go_quad_qr_multiply_qtl:
 * @qr: A QR decomposition.
 * @x: (inout): a vector.
 *
 * Replaces @x by Q^t * x
 **/

/**
 * go_quad_qr_newD: (skip)
 * @A: Source matrix.
 *
 * QR decomposition of a matrix using Householder matrices.
 *
 * @A is an m-times-n matrix with m >= n.
 *
 * The returned structure holds the Householder vectors in an internal
 * m-times-n matrix: n vectors of different lengths, n, n-1, ..., 1
 * (or null for the degenerate case).  The matrix Q of size m-times-m
 * is implied from them.
 *
 * R is a matrix of size n-times-n.  (To get the m-times-n version
 * of R, simply add m-n null rows.)
 *
 * Returns: (transfer full): a new #GOQuadQR.
 **/

/**
 * go_quad_qr_newl: (skip)
 * @A: Source matrix.
 *
 * QR decomposition of a matrix using Householder matrices.
 *
 * @A is an m-times-n matrix with m >= n.
 *
 * The returned structure holds the Householder vectors in an internal
 * m-times-n matrix: n vectors of different lengths, n, n-1, ..., 1
 * (or null for the degenerate case).  The matrix Q of size m-times-m
 * is implied from them.
 *
 * R is a matrix of size n-times-n.  (To get the m-times-n version
 * of R, simply add m-n null rows.)
 *
 * Returns: (transfer full): a new #GOQuadQR.
 **/

/**
 * go_quad_qr_rD:
 * @qr: A QR decomposition.
 *
 * Returns: the small R from the decomposition, i.e., a square matrix
 * of size n.  To get the large R, if needed, add m-n zero rows.
 **/

/**
 * go_quad_qr_rl:
 * @qr: A QR decomposition.
 *
 * Returns: the small R from the decomposition, i.e., a square matrix
 * of size n.  To get the large R, if needed, add m-n zero rows.
 **/

/**
 * go_quad_scalbnD:
 * @res: (out): result location
 * @a: quad-precision value
 * @n: exponent
 *
 * This function scales @a by radix to the power of @n, storing the result in @res.
 **/

/**
 * go_quad_scalbnl:
 * @res: (out): result location
 * @a: quad-precision value
 * @n: exponent
 *
 * This function scales @a by radix to the power of @n, storing the result in @res.
 **/

/**
 * go_quad_sinD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the sine of @a, storing the result in @res.
 **/

/**
 * go_quad_sinl:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the sine of @a, storing the result in @res.
 **/

/**
 * go_quad_sinpiD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the sine of @a times pi, storing the result in @res.
 * This is more accurate than actually doing the multiplication.
 **/

/**
 * go_quad_sinpil:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function computes the sine of @a times pi, storing the result in @res.
 * This is more accurate than actually doing the multiplication.
 **/

/**
 * go_quad_sqrtD:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function takes the square root of @a, storing the result in @res.
 **/

/**
 * go_quad_sqrtl:
 * @res: (out): result location
 * @a: quad-precision value
 *
 * This function takes the square root of @a, storing the result in @res.
 **/

/**
 * go_quad_startD:
 *
 * Initializes #GOQuad arithmetic. Any use of #GOQuad must occur between calls
 * to go_quad_startD() and go_quad_end().
 *
 * Returns: (transfer full): a pointer to pass to go_quad_end() when done.
 **/

/**
 * go_quad_startl:
 *
 * Initializes #GOQuad arithmetic. Any use of #GOQuad must occur between calls
 * to go_quad_startl() and go_quad_end().
 *
 * Returns: (transfer full): a pointer to pass to go_quad_end() when done.
 **/

/**
 * go_quad_subD:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function subtracts @a and @b, storing the result in @res.
 **/

/**
 * go_quad_subl:
 * @res: (out): result location
 * @a: quad-precision value
 * @b: quad-precision value
 *
 * This function subtracts @a and @b, storing the result in @res.
 **/

/**
 * go_quad_valueD:
 * @a: quad-precision value
 *
 * Returns: closest double precision value to @a.  As an exception,
 * this may be called outside go_quad_start and go_quad_end sections.
 **/

/**
 * go_quad_valuel:
 * @a: quad-precision value
 *
 * Returns: closest double precision value to @a.  As an exception,
 * this may be called outside go_quad_start and go_quad_end sections.
 **/

/**
 * go_qweibullD:
 * @p: probability
 * @shape: shape parameter of the Weibull distribution
 * @scale: scale parameter of the Weibull distribution
 * @lower_tail: whether @p is a lower tail probability
 * @log_p: whether @p is given as a logarithm
 *
 * Computes the quantile of the Weibull distribution for probability @p.
 *
 * Returns: the value corresponding to @p.
 **/

/**
 * go_qweibulll:
 * @p: probability
 * @shape: shape parameter of the Weibull distribution
 * @scale: scale parameter of the Weibull distribution
 * @lower_tail: whether @p is a lower tail probability
 * @log_p: whether @p is given as a logarithm
 *
 * Computes the quantile of the Weibull distribution for probability @p.
 *
 * Returns: the value corresponding to @p.
 **/

/**
 * go_range_averageD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The average of the input values will be stored in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_averagel:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The average of the input values will be stored in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_constantD:
 * @xs: (array length=n): values.
 * @n: number of values
 *
 * Returns: 1 if range is constant, 0 otherwise.
 */

/**
 * go_range_constantl:
 * @xs: (array length=n): values.
 * @n: number of values
 *
 * Returns: 1 if range is constant, 0 otherwise.
 */

/**
 * go_range_decreasingD:
 * @xs: (array length=n): values.
 * @n: number of values
 *
 * Returns: 1 if range is decreasing, 0 otherwise.
 */

/**
 * go_range_decreasingl:
 * @xs: (array length=n): values.
 * @n: number of values
 *
 * Returns: 1 if range is decreasing, 0 otherwise.
 */

/**
 * go_range_devsqD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The sum of the input values deviation from the mean will be stored
 * in @res.  An empty input is not an error: @res is set to 0.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_devsql:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The sum of the input values deviation from the mean will be stored
 * in @res.  An empty input is not an error: @res is set to 0.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_fractile_interD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 * @f: fractile
 *
 * This function computes the interpolated fractile given by @f and
 * stores it in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_fractile_inter_nonconstD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 * @f: fractile
 *
 * This function computes the interpolated fractile given by @f and
 * stores it in @res.
 * Unlike go_range_fractile_inter, this function may reorder the
 * elements of @xs.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_fractile_inter_nonconstl:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 * @f: fractile
 *
 * This function computes the interpolated fractile given by @f and
 * stores it in @res.
 * Unlike go_range_fractile_inter, this function may reorder the
 * elements of @xs.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_fractile_inter_sortedD:
 * @xs: (array length=n): values, which must be sorted.
 * @n: number of values
 * @res: (out): result.
 * @f: fractile
 *
 * This function computes the interpolated fractile given by @f and
 * stores it in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_fractile_inter_sortedl:
 * @xs: (array length=n): values, which must be sorted.
 * @n: number of values
 * @res: (out): result.
 * @f: fractile
 *
 * This function computes the interpolated fractile given by @f and
 * stores it in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_fractile_interl:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 * @f: fractile
 *
 * This function computes the interpolated fractile given by @f and
 * stores it in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_increasingD:
 * @xs: (array length=n): values.
 * @n: number of values
 *
 * Returns: 1 if range is increasing, 0 otherwise.
 */

/**
 * go_range_increasingl:
 * @xs: (array length=n): values.
 * @n: number of values
 *
 * Returns: 1 if range is increasing, 0 otherwise.
 */

/**
 * go_range_maxD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The maximum of the input values will be stored in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_maxabsD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The maximum of the absolute values of the input values will be stored
 * in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_maxabsl:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The maximum of the absolute values of the input values will be stored
 * in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_maxl:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The maximum of the input values will be stored in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_median_interD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * This function computes the interpolated median and stores it in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_median_inter_nonconstD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * This function computes the interpolated median and stores it in @res.
 * Unlike go_range_median_inter, this function may reorder the
 * elements of @xs.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_median_inter_nonconstl:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * This function computes the interpolated median and stores it in @res.
 * Unlike go_range_median_inter, this function may reorder the
 * elements of @xs.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_median_inter_sortedD:
 * @xs: (array length=n): values, which must be sorted.
 * @n: number of values
 * @res: (out): result.
 *
 * This function computes the interpolated median and stores it in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_median_inter_sortedl:
 * @xs: (array length=n): values, which must be sorted.
 * @n: number of values
 * @res: (out): result.
 *
 * This function computes the interpolated median and stores it in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_median_interl:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * This function computes the interpolated median and stores it in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_minD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The minimum of the input values will be stored in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_minl:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The minimum of the input values will be stored in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_sortl:
 * @xs: (array length=n): values.
 * @n: number of values
 *
 * This function creates a sorted copy of @xs.
 *
 * Returns: (array length=n) (transfer full): a sorted copy of @xs.
 */

/**
 * go_range_sumD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The arithmetic sum of the input values will be stored in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_suml:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The arithmetic sum of the input values will be stored in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_sumsqD:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The arithmetic sum of the squares of the input values will be stored
 * in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_sumsql:
 * @xs: (array length=n): values.
 * @n: number of values
 * @res: (out): result.
 *
 * The arithmetic sum of the squares of the input values will be stored
 * in @res.
 *
 * Returns: 0 unless an error occurred.
 */

/**
 * go_range_vary_uniformlyD:
 * @xs: (array length=n): values.
 * @n: number of values
 *
 * Returns: 1 if range is either decreasing or increasing, 0 otherwise.
 */

/**
 * go_range_vary_uniformlyl:
 * @xs: (array length=n): values.
 * @n: number of values
 *
 * Returns: 1 if range is either decreasing or increasing, 0 otherwise.
 */

/**
  * go_reduce_piD:
  * @x: number to reduce
  * @e: scale between -1 and 8, inclusive.
  * @k: (out): location to return lower @e+1 bits of reduction count
  *
  * This function performs range reduction for trigonometric functions.
  *
  * Returns: a value, xr, such that x = xr + j * Pi/2^@e for some integer
  * number j and |xr| <=  Pi/2^(@e+1).  The lower @e+1 bits of j will be
  * returned in @k.
  */

/**
  * go_reduce_pil:
  * @x: number to reduce
  * @e: scale between -1 and 8, inclusive.
  * @k: (out): location to return lower @e+1 bits of reduction count
  *
  * This function performs range reduction for trigonometric functions.
  *
  * Returns: a value, xr, such that x = xr + j * Pi/2^@e for some integer
  * number j and |xr| <=  Pi/2^(@e+1).  The lower @e+1 bits of j will be
  * returned in @k.
  */

/**
 * go_regression_stat_destroyD:
 * @stat_: (transfer full) (nullable): statistics structure to destroy
 *
 * Decrements the reference count of @stat_ and frees it when the count
 * reaches zero.
 **/

/**
 * go_regression_stat_destroyl:
 * @stat_: (transfer full) (nullable): statistics structure to destroy
 *
 * Decrements the reference count of @stat_ and frees it when the count
 * reaches zero.
 **/

/**
 * go_regression_stat_newD:
 *
 * Creates a new regression statistics structure.
 *
 * Returns: (transfer full): a new #go_regression_stat_t.
 **/

/**
 * go_regression_stat_newl:
 *
 * Creates a new regression statistics structure.
 *
 * Returns: (transfer full): a new #go_regression_stat_t.
 **/

/**
 * go_render_generalD:
 * @layout: Optional #PangoLayout, probably preseeded with font attribute.
 * @str: a GString to store (not append!) the resulting string in.
 * @measure: (scope call): Function to measure width of string/layout.
 * @metrics: Font metrics corresponding to @measure.
 * @val: floating-point value.  Must be finite.
 * @col_width: intended max width of layout in the units that @measure uses.
 * A width of -1 means no restriction.
 * @unicode_minus: Use unicode minuses, not hyphens.
 * @numeral_shape: numeral shape identifier.
 * @custom_shape_flags: flags for using @numeral_shape.
 *
 * Render a floating-point value into @layout in such a way that the
 * layouting width does not needlessly exceed @col_width.  Optionally
 * use unicode minus instead of hyphen.
 **/

/**
 * go_render_generall:
 * @layout: Optional #PangoLayout, probably preseeded with font attribute.
 * @str: a GString to store (not append!) the resulting string in.
 * @measure: (scope call): Function to measure width of string/layout.
 * @metrics: Font metrics corresponding to @measure.
 * @val: floating-point value.  Must be finite.
 * @col_width: intended max width of layout in the units that @measure uses.
 * A width of -1 means no restriction.
 * @unicode_minus: Use unicode minuses, not hyphens.
 * @numeral_shape: numeral shape identifier.
 * @custom_shape_flags: flags for using @numeral_shape.
 *
 * Render a floating-point value into @layout in such a way that the
 * layouting width does not needlessly exceed @col_width.  Optionally
 * use unicode minus instead of hyphen.
 **/

/**
 * go_rintD:
 * @x: a number
 *
 * Returns: @x rounded to the nearest integer.
 */

/**
 * go_rintl:
 * @x: a number
 *
 * Returns: @x rounded to the nearest integer.
 */

/**
 * go_sinpiD:
 * @x: a number
 *
 * Returns: the sine of Pi times @x, but with less error than doing the
 * multiplication outright.
 */

/**
 * go_sinpil:
 * @x: a number
 *
 * Returns: the sine of Pi times @x, but with less error than doing the
 * multiplication outright.
 */

/**
 * go_sub_epsilonD:
 * @x: a number
 *
 * Returns: the next-smaller representable value, except that zero and
 * infinites are returned unchanged.
 */

/**
 * go_sub_epsilonl:
 * @x: a number
 *
 * Returns: the next-smaller representable value, except that zero and
 * infinites are returned unchanged.
 */

/**
 * go_tanpiD:
 * @x: a number
 *
 * Returns: the tangent of Pi times @x, but with less error than doing the
 * multiplication outright.
 */

/**
 * go_tanpil:
 * @x: a number
 *
 * Returns: the tangent of Pi times @x, but with less error than doing the
 * multiplication outright.
 */

/**
 * go_truncD:
 * @x: number to truncate
 *
 * Truncates @x toward zero.
 *
 * Returns: @x rounded toward zero.
 **/

/**
 * go_truncl:
 * @x: number to truncate
 *
 * Truncates @x toward zero.
 *
 * Returns: @x rounded toward zero.
 **/

// --- END AUTO-GENERATED DOCUMENTATION MARKER ---

#!/usr/bin/perl -w
# -----------------------------------------------------------------------------
# Run the gtk widget tests against a virtual display.
#
# This runs the display-dependent part of test-gtk: the widgets are built,
# configured, realized and destroyed.  Xvfb is preferred, with Xephyr and
# then Broadway (broadwayd) as fallbacks; see start_virtual_display in
# GofficeTest.pm.  Xephyr needs a parent DISPLAY.  The test is skipped when
# no virtual display can be started here.  On success the widget tests must
# actually have run; silently skipping them is a failure.
#
# Usage: t2005-gtk-xvfb.pl [--valgrind]

use strict;
use lib ($0 =~ m|^(.*/)| ? $1 : ".");
use GofficeTest;

my $cmd = './test-gtk';
my $valgrind = 0;

foreach my $arg (@ARGV) {
    $valgrind = 1 if $arg eq '--valgrind';
}

&message ("Run the gtk tests against a virtual display.");

if (!-x $cmd) {
    my $dir = $0 =~ m|^(.*/)| ? $1 : './';
    my $base = $0;

    die "test-gtk is not built; run make first.\n" unless -x "${dir}test-gtk";
    $base =~ s|^.*/||;
    chdir $dir or die "Cannot change to $dir: $!\n";
    # Pretend we were started from the build directory so that the
    # relative paths in GofficeTest keep working.
    $0 = "./$base";
    $topsrc = '..';
}

&start_virtual_display ();

if ($valgrind) {
    &test_valgrind ($cmd, 1);
} else {
    my $output = `$cmd 2>&1`;
    my $err = $?;

    &dump_indented ($output);
    &system_failure ($cmd, $err) if $err;

    die "the gtk widget tests were skipped despite the virtual display\n"
	if $output =~ /skipped gtk display tests/;

    print STDERR "Pass\n";
}

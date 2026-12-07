#!/usr/bin/perl -w
# -----------------------------------------------------------------------------
# Run the canvas tests against a virtual display.
#
# Xvfb is preferred, with Xephyr and then Broadway (broadwayd) as
# fallbacks; see start_virtual_display in GofficeTest.pm.  Xephyr needs a
# parent DISPLAY.  The test is skipped when no virtual display can be
# started here.  On success the canvas widget tests must actually have run;
# silently skipping them is a failure.
#
# Usage: t2001-canvas-xvfb.pl [--valgrind]

use strict;
use lib ($0 =~ m|^(.*/)| ? $1 : ".");
use GofficeTest;
use Cwd;

my $cmd = './test-canvas';
my $valgrind = 0;

foreach my $arg (@ARGV) {
    $valgrind = 1 if $arg eq '--valgrind';
}

&message ("Run the canvas tests against a virtual display.");

if (!-x $cmd) {
    my $dir = $0 =~ m|^(.*/)| ? $1 : './';
    my $base = $0;

    die "test-canvas is not built; run make first.\n" unless -x "${dir}test-canvas";
    $base =~ s|^.*/||;
    chdir $dir or die "Cannot change to $dir: $!\n";
    # Pretend we were started from the build directory so that the
    # relative paths in GofficeTest keep working.
    $0 = "./$base";
    $topsrc = '..';
}

# Plot plugins come from the source tree (plugin.xml descriptors) and the
# build tree (modules); in an in-tree build the two coincide.  Automake
# supplies the directories from the Makefile; fall back on the paths
# relative to the tests directory.  The graph tooltip test needs them.
{
    my $srcdir = exists $ENV{'GOFFICE_TEST_SRCDIR'}
	? $ENV{'GOFFICE_TEST_SRCDIR'} : $topsrc;
    my $builddir = exists $ENV{'GOFFICE_TEST_BUILDDIR'}
	? $ENV{'GOFFICE_TEST_BUILDDIR'} : $top_builddir;
    my @dirs;
    my %seen;

    foreach my $d ("$srcdir/plugins", "$builddir/plugins") {
	my $key = -d $d ? Cwd::abs_path ($d) : $d;
	next if $seen{$key}++;
	push @dirs, $d;
    }
    $ENV{'GOFFICE_TEST_PLUGIN_DIRS'} = join (':', @dirs);
}

&start_virtual_display ();

if ($valgrind) {
    &test_valgrind ($cmd, 1);
} else {
    my $output = `$cmd 2>&1`;
    my $err = $?;

    &dump_indented ($output);
    &system_failure ($cmd, $err) if $err;

    die "the canvas tests were skipped despite the virtual display\n"
	if $output =~ /skipped canvas tests/;

    print STDERR "Pass\n";
}

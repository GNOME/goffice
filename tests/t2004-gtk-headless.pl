#!/usr/bin/perl -w
# -----------------------------------------------------------------------------
# Run the display-independent gtk tests without any display connection.
#
# Color groups and the url helpers work without a display; the widget tests
# need one and are skipped.  t2005-gtk-xvfb.pl runs those against a virtual
# display.  The test program must still have exercised the display-independent
# groups on success.
#
# Usage: t2004-gtk-headless.pl [--valgrind]

use strict;
use lib ($0 =~ m|^(.*/)| ? $1 : ".");
use GofficeTest;

my $cmd = './test-gtk';
my $valgrind = 0;

foreach my $arg (@ARGV) {
    $valgrind = 1 if $arg eq '--valgrind';
}

&message ("Run the gtk tests without a display connection.");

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

delete $ENV{'DISPLAY'};
delete $ENV{'WAYLAND_DISPLAY'};

if ($valgrind) {
    $ENV{'GOFFICE_TEST_UNDER_VALGRIND'} = 1;
    &test_valgrind ($cmd, 1);
} else {
    my $output = `$cmd 2>&1`;
    my $err = $?;

    &dump_indented ($output);
    &system_failure ($cmd, $err) if $err;

    die "the display-independent gtk tests did not run\n"
	unless $output =~ /color group/;

    print STDERR "Pass\n";
}

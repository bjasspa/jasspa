#!/usr/bin/perl
# hktest_comment header
# hktest_comment_cont hktest_indent
use strict;
use warnings;

my $hktest_code_a = 1; # hktest_comment one
my $hktest_code_b = "# hktest_string_a"; my $hktest_code_c = 1;
my $hktest_code_d = '# hktest_string_b \' hktest_string_c'; my $hktest_code_e = 1;
my @hktest_code_f = (1, 2); my $hktest_code_g = $#hktest_code_f; my $hktest_code_h = 1;
my $hktest_code_i = $hktest_code_b =~ m/["']/; my $hktest_code_j = 1;

sub hktest_func_one {
    my ($hktest_body_one) = @_;
    if ($hktest_body_one > 1) {
        $hktest_body_one++;
    } elsif ($hktest_body_one) {
        $hktest_body_one--;
    }
    return $hktest_body_one;
}

sub hktest_func_two10
{
    my %hktest_body_two = (a => 1);
    foreach my $k (keys %hktest_body_two) {
        print "$k\n";
    }
}

hktest_func_one($hktest_code_a);
hktest_func_two10(); # TODO hktest_todo_a
# todo hktest_todo_b

__END__

=head1 NAME

hktest_string_pod

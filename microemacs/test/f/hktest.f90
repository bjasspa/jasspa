! hktest_comment header hktest_indent
module hktest_item_mod
    implicit none
    integer :: hktest_code_a = 1 ! hktest_comment one don't
    character(len=20) :: hktest_code_b = "! hktest_string_a"
    character(len=20) :: hktest_code_c = '! hktest_string_b'; integer :: hktest_code_d
    character(len=20) :: hktest_code_e = '\'; integer :: hktest_code_f ! hktest_comment two
    type :: hktest_code_point
        integer :: x
    end type hktest_code_point
    type(hktest_code_point) :: hktest_code_p
contains
    integer function hktest_func_one(a) result(r)
        integer, intent(in) :: a
        integer :: hktest_code_g
        r = 0
        if (a > 1) then
            r = 1
        else if (a > 0) then
            r = 2
        else
            r = 3
        end if
        if (a > 5) r = 4
        do hktest_code_g = 1, 10
            r = r + hktest_code_g
        end do
        select case (a)
        case (1)
            r = r + 1
        case default
            r = r + 2
        end select
    end function hktest_func_one
end module hktest_item_mod

subroutine hktest_func_two(a)
    integer :: a
    integer :: hktest_body_two
    hktest_body_two = a ! hktest_comment three
    print *, "hktest_string_c if", hktest_body_two
end subroutine hktest_func_two

program hktest_item_prog
    use hktest_item_mod
    integer :: hktest_body_prog
    hktest_body_prog = hktest_func_one(1)
    call hktest_func_two(hktest_body_prog)
end program hktest_item_prog

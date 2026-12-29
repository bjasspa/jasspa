# syntax=docker/dockerfile:1
# hktest_comment header
# hktest_comment_cont
ARG hktest_code_num_a=22.04
FROM ubuntu:22.04 AS hktest_item_build
ENV hktest_code_c="# hktest_string_a" hktest_code_d='hktest_string_b' hktest_code_e=a#b
# hktest_comment one
RUN hktest_body_build && \
    # hktest_comment two
    if [ $hktest_code_f ]; then hktest_code_g; fi
# TODO hktest_todo

FROM --platform=linux/amd64 hktest_item_image
COPY --from=hktest_code_h /a /b
CMD ["hktest_string_c", "hktest_string_d"]
RUN hktest_body_image

-- hktest_comment header
-- hktest_comment_cont
module HkTest where

import Data.List (sort)

hktest_code_a = 1 -- hktest_comment one
hktest_code_b = "-- hktest_string_a"; hktest_code_c = 1
hktest_code_d = "hktest_string_b \" -- hktest_string_c"; hktest_code_e = 1
hktest_code_f = '"'; hktest_code_g = 1
{- hktest_comment two don't
hktest_comment_cont three -} hktest_code_h = 1
hktest_code_i' = 1; hktest_code_j = 1

data HkData = HkData Int

hktest_func_one :: Int -> [Int] -> Int
hktest_func_one a b = hktest_body_one
  where
    hktest_body_one = a + sum b

hktest_func_two :: Int -> Int
hktest_func_two a
  | a > 1 = hktest_body_two
  | otherwise = 0
  where hktest_body_two = a

main :: IO ()
main = print (hktest_func_one 1 [2])

public class Exec {
    static void f() {
        throw new RuntimeException("oops");
    }
    public static void main(String[] args) {
        System.out.println("ok " + args.length);
        java.util.List.of(1).forEach(x -> f());
    }
}

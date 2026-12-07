package uk.co.firozansari.ndkexperiments;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Base64;
import java.util.List;

/**
 * Pure-JVM utility helpers (zero Android framework dependencies so they run in fast host unit tests).
 */
public final class Utils {

    private Utils() {}

    /**
     * Decodes a Base64-encoded UTF-8 string. Returns {@code "Error"} for null or malformed input.
     */
    public static String decode(String input) {
        if (input == null || input.trim().isEmpty()) {
            return "Error";
        }
        try {
            byte[] data = Base64.getDecoder().decode(input.trim());
            return new String(data, StandardCharsets.UTF_8);
        } catch (IllegalArgumentException e) {
            return "Error";
        }
    }

    /**
     * Parses a comma-separated list of integers (e.g. {@code "10, 20, 30, 40"}).
     *
     * @throws IllegalArgumentException if input is null, blank, or contains non-integer tokens.
     */
    public static int[] parseIntCsv(String csv) {
        if (csv == null || csv.trim().isEmpty()) {
            throw new IllegalArgumentException("Input numbers cannot be empty");
        }
        String[] parts = csv.split(",");
        List<Integer> parsed = new ArrayList<>(parts.length);
        for (String raw : parts) {
            String trimmed = raw.trim();
            if (trimmed.isEmpty()) {
                continue;
            }
            try {
                parsed.add(Integer.parseInt(trimmed));
            } catch (NumberFormatException e) {
                throw new IllegalArgumentException("Invalid integer: '" + trimmed + "'", e);
            }
        }
        if (parsed.isEmpty()) {
            throw new IllegalArgumentException("Input numbers cannot be empty");
        }
        int[] result = new int[parsed.size()];
        for (int i = 0; i < parsed.size(); i++) {
            result[i] = parsed.get(i);
        }
        return result;
    }

    /**
     * Formats raw bytes as an uppercase hexadecimal string for displaying Direct ByteBuffer contents.
     */
    public static String toHex(byte[] bytes, int length) {
        if (bytes == null || length <= 0) {
            return "";
        }
        int count = Math.min(bytes.length, length);
        StringBuilder sb = new StringBuilder(count * 3);
        for (int i = 0; i < count; i++) {
            if (i > 0) sb.append(' ');
            sb.append(String.format("%02X", bytes[i] & 0xFF));
        }
        return sb.toString();
    }
}

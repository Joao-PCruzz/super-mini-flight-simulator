// Struct que cria um vetor com 3 coordenadas e a flag de ponto ou vetor com operações básicas
struct Vetor3 {
    std::array<float, 4> coordinates;
    // Soma dois vetores
    Vetor3 operator+(const Vetor3& v) const { return {coordinates[0] + v.coordinates[0], coordinates[1] + v.coordinates[1], coordinates[2] + v.coordinates[2]}; }
    // Subtração de dois vetores
    Vetor3 operator-(const Vetor3& v) const { return {coordinates[0] - v.coordinates[0], coordinates[1] - v.coordinates[1], coordinates[2] - v.coordinates[2]}; }
    // Multiplica um vetor por um escalar
    Vetor3 operator*(float escalar) const { return {coordinates[0] * escalar, coordinates[1] * escalar, coordinates[2] * escalar}; } 
    // Calcula o tamanho real
    float tamanho() const { return std::sqrt(coordinates[0]*coordinates[0] + coordinates[1]*coordinates[1] + coordinates[2]*coordinates[2]); }
    // Aplica a normalização ao vetor
    Vetor3 normalizado() const {
        float tam = tamanho();
        if (tam == 0.0f) return {0.0f, 0.0f, 0.0f, 0.0f};
        return {coordinates[0]/tam, coordinates[1]/tam, coordinates[2]/tam, 0.0f};
    }
};

 // Operação de dot (produto escalar) entre vetores
float dot(const Vetor3& v, const Vetor3& w) { return (w.coordinates[0] * v.coordinates[0]) + (w.coordinates[1] * v.coordinates[1]) + (w.coordinates[2] * v.coordinates[2]); }

Vetor3 cross(const Vetor3& v, const Vetor3& w)
{
    Vetor3 u;
    u.coordinates[0] = v.coordinates[1] * w.coordinates[2] - w.coordinates[1] * v.coordinates[2];
    u.coordinates[1] = v.coordinates[2] * w.coordinates[0] - w.coordinates[2] * v.coordinates[0];
    u.coordinates[2] = v.coordinates[0] * w.coordinates[1] - w.coordinates[0] * v.coordinates[1];
    u.coordinates[3] = 0.0f;
    return u;
}

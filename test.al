int nums[5];
int total;

int square ( int z )
  begin
    write "   inside square of ";
    write z;
    write " is ";
    return z * z;
  end

void main(void) begin
  int i;
  int t;

  i = 0;
  total = 0;

  while i < 5 do
  begin
    write "enter value  ";
    read nums[i];
    i = i + 1;
  end

  i = 0;

  while i < 5 do
  begin
    t = square(nums[i]);
    write t;
    total = total + t;
    i = i + 1;
  end

  write "  total is ";
  write total;
end

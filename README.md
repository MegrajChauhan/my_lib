## My Lib
A collection of basic wrappers for some electronic components to make it easier to use them. It is recommended to use existing libraries that implement similar functionality for any 
specific module provided by this library- if any libraries exist at all. This collection of abstractions can be expanded and used as you wish in whatever fashion you desire as long as 
it does not bring harm to any individual, group, or organization (though, I doubt your intelligence if you used **THIS** for a serious project).

*My Lib* is focused on abstractions for generic electronic devices found in the country of **_Nepal_**, which are usually cheap and generic knock-offs of the real deals. 

### Project Structure
- `my_lib`: The main library code.

Ignore the rest.

### Inside the Project
`my_lib` contains one module **_(not C++ modules but files)_** for one electronic device. Each module is named after the *"technical"* name of the electronic device it is supposed to
abstract. Each module uses the same `my_lib` namespace and defines its own constants. There are lots of documenting comments across the modules and each module is simple and easy to follow.
Thus, you may go around file by file to understand each module.
